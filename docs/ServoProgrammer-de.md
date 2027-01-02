# Servo-Programmierer für KST- und Chaservo-Servos

<sub>[English](ServoProgrammer.md) · **Deutsch**</sub>

Auf der Seite KST änderst du die Einstellungen, die in einem Servo von KST oder
Chaservo gespeichert sind, zum Beispiel Mitte, Tempo und Drehrichtung. Du
brauchst nur das Servo. Stecke am besten eine SD-Speicherkarte ins Panel:
Darauf sichert die RCbench die alten Werte vor dem ersten Schreiben.

![Ein Servo steckt im Programmierport (J1), dem rechten Anschluss für Servos, auf dem Platz ganz links. Das orange Signalkabel ist oben](img/de/first-servo-program.png)

Stecke das Servo in den Programmierport (J1), Signal (orange, gelb oder weiß)
nach oben. Nur beim älteren Carrier V1 kommt es nach unten. Auch ein HV-Servo
(Hochvolt) kommt hierher, und immer nur eines.

Öffne im Menü SERVO, dann KST. Tippe zuerst auf die Zeile PORT und wähle den
Platz, zum Beispiel J1-1 ganz links. Halte dann VERBINDEN 2s: Das Panel schaltet
die 5V ein und liest das Servo aus. Bis du n WERTE SCHREIBEN hältst, ändert sich
im Servo nichts. Weiter:
[Der Port auf dem Carrier](#der-port-auf-dem-rbmod-carrier) und
[Ändern](#ändern).

Die Servoprogrammierung liest die 32 Register eines KST- oder Chaservo-Servos
über dessen Signalleitung aus, zeigt sie als Einstellungen und schreibt
geänderte Werte zurück. Die Servos beider Marken verwenden dasselbe Protokoll
und denselben Registersatz. Die Seite KST liegt über der linken Karte von
[SERVO](Screens-bench-de.md#servo). Das Home-Feld führt zurück zum Hub; die
Sitzung hat kein SCHLIESSEN. Die rechte Karte ist die Karte BEREIT mit PORT, der
Versorgung, die **VERBINDEN** schaltet, und dem gelesenen Servo; die Mitte der
Fußleiste ist **WERTE SCHREIBEN** der Sitzung. Die Seite KST hat kein **SERVO
EIN** ([Bildschirme: Programmierer](Screens-bench-de.md#programmierer)). Das
Öffnen beendet einen laufenden automatischen Test als `vom Bediener gestoppt`.
Die Kachel ist mit `IOMCU OHNE SERVO PWM` grau und öffnet nichts, solange der
IOmcu, die RP2350-Platine, kein Servo-PWM meldet, auch wenn kein IOmcu
antwortet. Servos von Hitec haben eine eigene Programmierung auf der Kachel
HITEC und demselben Port ([Servoprogrammierung für
Hitec-Servos](HitecProgrammer-de.md)); solange sie den Port hält, ist diese
Kachel mit `PORT BELEGT` grau, und das Einschalten und das Netzteil bleiben
gesperrt wie unter diesem Programmierer.

KST und Chaservo sind Namen oder Marken ihrer jeweiligen Inhaber. rcbench
ist unabhängig: es ist mit ihnen nicht verbunden und wird von ihnen weder
unterstützt noch gesponsert. Die Namen sagen, mit welchen Servos der
Programmierer arbeitet.
[Rechtliche Hinweise und Haftungsausschluss](../README-de.md#rechtliche-hinweise-und-haftungsausschluss)
enthält den Hinweis des Projekts.

Registerlayout und Timing stammen von 1 Tool Card #2, der
Programmierkarte von KST, und 1 Chaservo-Servo unbekannten Typs. Die Wirkung eines Registers auf die
Bewegung des Servos ist nicht gemessen: Namen, Einheiten und Limits sind
die, die das Hersteller-Tool anzeigt und annimmt.
[Was offen ist](#offene-messungen) nennt, was ein Prüfstand messen muss,
bevor man sich auf ein Schreiben verlässt.

![Der Programmierer, der Tester hält den Port](img/de/servo-kst.png)

## Randbedingungen

- Der IOmcu spricht Protokoll 4.13 oder neuer. Mit einem älteren sagt
  das Overlay `Dieser IOmcu kann noch kein Servo programmieren.` und
  `Aktualisiere den IOmcu auf Version 0.17.0 oder neuer.`, und jedes
  Bedienelement ist aus; das Home-Feld führt zurück zum Hub.
- **VERLASSEN** mit seinem Warten braucht Protokoll 4.15 auf dem
  IOmcu. Ein älterer wird
  [benannt und ohne es behandelt](#ein-iomcu-vor-link-version-415).

  ![Ein IOmcu ohne den Port](img/de/servo-kst-nopage.png)

- Schließe das Servo an einen Programmierport des IOmcu an, PROG-PORT 1
  bis 4, mit FUNKTION SERVO PWM und einem zugeordneten Pin. Auf Platinen
  mit frei zuweisbaren Pins verwendet Port 1 standardmäßig GPIO 13,
  Pad 17 des Bring-up-Moduls. Die Pins für Ports 2 bis 4 stellst du auf
  ihren Einträgen PROG-PORT ein. Der rbmod-Carrier hat die unten genannten
  festen Pins. Programmierports sind von den Ausgangskanälen und Slots
  auf OUTPUTS getrennt.
- **SERVO-TESTER** muss diesen Port auswählen: PORT 1, PORT 2, PORT 3 oder
  PORT 4 ([das Ziel](#das-ziel)). Mit den Standardausgängen OUTPUTS als
  Ziel kann keine Programmiersitzung starten. Auf dem rbmod-Carrier ab
  Protokoll 4.48 wählst du den Port direkt über die Portzeile im Reiter
  SERVO der Servoprogrammierung; dabei wird seine Funktion SERVO PWM
  angefordert.
  Auf anderen Platinen verwendest du SETUP > OUTPUTS.
- Schließe jeweils nur ein Servo an.
- Der Port verwendet entweder PWM (Pulsweitenmodulation) oder den
  Programmiermodus, nie beides gleichzeitig. Solange der Port im Programmieren ist, sendet der Tester keinen
  Puls darauf, und seine Zeile **SOLL-PULSBREITE** zeigt `---`.
- Programmieren und SERVO oder MOTOR EIN schließen sich aus. **VERBINDEN** wird
  abgelehnt mit
  `SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.`,
  wenn eine Rolle eingeschaltet ist, das Einschalten angefragt ist oder ein
  Finger auf **SERVO EIN** liegt. Solange der Port gehalten wird, von
  **VERBINDEN** bis er PWM meldet, schaltet kein Bildschirm SERVO oder MOTOR
  ein: **SERVO EIN** auf den anderen SERVO-Seiten und **MOTOR EIN** auf MOTOR &
  ESC sind gesperrt gezeichnet; ein Druck darauf schaltet nichts und zeigt den
  Hinweis
  `Einschalten gesperrt: Servoprogrammierung belegt einen Port. Öffne sie, tippe auf VERLASSEN.`
  Ein Lauf des ESC-Stick-Programmierers startet nicht und meldet
  `Servoprogrammierung belegt einen Port. Tippe zuerst auf SERVO auf VERLASSEN.`
  Ein Einschalten, das den Prüfstand auf anderem Weg erreicht, wird mit
  demselben Hinweis abgelehnt. **SERVO AUS**, **MOTOR AUS** und **STOP** wirken
  in jedem Zustand. Bei SERVO oder MOTOR EIN werden das Lesen, das Prüfen, das
  Schreiben, das Zurückspielen und das Lösen der Kopplung mit derselben Zeile
  wie **VERBINDEN** abgelehnt; **VERLASSEN** wird angenommen.
- Auf dem rbmod-Carrier schaltet die Sitzung die feste 5V-Versorgung der
  Programmierports. Auf anderen Platinen stellt **VERBINDEN** die
  Servoversorgung ein, sofern ein PD mini antwortet
  ([die Versorgung](#die-versorgung)). Ohne PD mini kann der Prüfstand
  dort die Versorgung nicht einstellen und verwendet sie wie vorhanden.
- Ein Servo tritt nur aus einem Einschalten in den Programmiermodus ein
  und handelt nach einem geschriebenen Wert erst ab seinem nächsten
  Einschalten. Ein Chaservo am Prüfstand (2026-10-16) überging die
  Einstiegssequenz bei eingeschalteter Versorgung und folgte nach einem
  Schreiben keinem PWM, bis seine Versorgung 4s aus und wieder an war. Mit
  einem antwortenden PD mini schaltet der Programmierer die Versorgung bei
  **VERBINDEN** mit eingeschaltetem Ausgang und bei **VERLASSEN** nach
  einem Schreiben 1s aus und wieder ein; ohne ihn tut es der Bediener
  ([der Versorgungszyklus](#der-versorgungszyklus)).
- Wähle den Servotyp V6 oder V8 in der Zeile **TYP**
  ([der Servotyp](#der-servotyp)). Der Vorschlag des Panels aus 20k_sel ist
  eine Vermutung und als solche markiert.
- Ob eine gegebene Hardware die Antwort des Servos zum Pin zurückführt,
  weiß der IOmcu nicht. Ein Servo an einem Port, der es nicht tut,
  beendet **VERBINDEN** mit
  `Kein Servo antwortet. Prüfe Stecker, Versorgung und Port.`

## Das Ziel

Der Tester auf SERVO steuert die Standard-Servoausgänge oder einen
Programmierport. **SERVO-TESTER** wählt zwischen OUTPUTS, PORT 1, PORT 2,
PORT 3 und PORT 4. Auf jedem Eintrag PROG-PORT unter **SETUP** > **OUTPUTS**
stehen dafür zwei Bedienelemente:

| Bedienelement | Werte | Wirkung |
| --- | --- | --- |
| SERVO-TESTER | **OUTPUTS**, **PORT n** (der Port des Eintrags); auf dem rbmod-Carrier **J2**, **J1-n** | was der Sweep, **ZENTRIEREN**, **FREIGEBEN**, das Halten einer Stellung und der automatische Test treiben |
| PORT-PWM | **EIN**, **AUS** | ob der Programmierport den Puls des Testers ausgibt, solange er das Ziel ist |

Die Taste PORT auf der rechten Karte jeder Funktionsseite von SERVO setzt
SERVO-TESTER ebenso: ein Tippen öffnet über der linken Karte eine Liste mit den
Servoausgängen und den 4 Programmierports ([Bildschirme:
Portnamen](Screens-bench-de.md#portnamen)). Das Verlassen von SERVO schaltet
SERVO aus und beendet einen Sweep oder einen Test, wie jeder Weg aus dem
Bildschirm.

![Der Eintrag PROG-PORT von OUTPUTS](img/de/outputs-port.png)

Beide Werte werden mit den SERVO-Einstellungen gespeichert, SERVO-TESTER als
OUTPUTS, PORT 1, PORT 2, PORT 3 oder PORT 4. Die Taste PORT nennt das
aktive Ziel: `GPIO 13 PROG-PORT 1`, in der Warnfarbe nur, solange der Puls
des Ports aus ist, oder `GPIO 4 SERVO PWM` für die als SERVO PWM gebundenen Pins. Ein Port mit
FUNKTION KEINE ist kein Ziel: sein Eintrag sperrt **PORT n** und sagt
`DER SERVO-TESTER BRAUCHT DIE FUNKTION SERVO PWM`. Ein gespeicherter Wert
1, der PROG-PORT eines Panels mit einem Port, gilt als PORT 1. **SERVO-TESTER**
wechselt nur bei SERVO und MOTOR AUS, ohne laufenden Sweep
und ohne laufenden Test, und wenn der Port nicht im Programmieren ist; das
Panel gibt eine gehaltene Stellung frei, bevor es den IOmcu um das
andere Ziel bittet. **PORT-PWM** geht nach derselben Regel ein. Es geht
aus, wenn der Port nicht im Programmieren ist und weder Sweep noch Test
läuft, bei SERVO EIN wie AUS. Mit **OUTPUTS** als Ziel ist **PORT-PWM**
gesperrt. Ein gesperrtes Segment ist umrandet und ohne Akzentfarbe
gezeichnet, und die Zeile darunter nennt den Grund:

| Zeile | Bedingung |
| --- | --- |
| `SERVOPROGRAMMIERUNG BELEGT DEN PORT: VERLASSE SIE ERST` | der Programmierer hat den Port |
| `GESPERRT: SCHALTE AUS ODER WARTE, BIS TEST ODER SWEEP ENDET` | SERVO oder MOTOR ist EIN oder soll es werden, oder ein Sweep oder ein Test läuft |
| `SERVO-TESTER STEUERT PROG-PORT 3` | der Eintrag eines anderen Ports: der Tester steuert Port 3 |
| `PORT-PWM: WÄHLE ZUERST AUF SERVO MIT PORT EINEN PROG-PORT` | **PORT-PWM** auf einem Eintrag, dessen Port nicht das Ziel ist |

Die Taste PORT auf der rechten Karte öffnet keine Liste, solange SERVO oder
MOTOR EIN ist, ein Einschalten angefordert ist oder der Programmierer den Port
hat; das Alarmband nennt die Sperre.

Solange der Programmierer den Port hat, ändert sich keine der beiden
Zeilen: von **VERBINDEN** bis der Port nach **VERLASSEN** wieder in PWM
ist, während jedes Vorgangs und solange der IOmcu den Port außerhalb
von PWM meldet. Die Taste PORT und beide Segmente sind gesperrt gezeichnet, ein Zurücksetzen der
Einstellungen lässt die zwei Werte stehen, das Panel schreibt nichts in die
Seite des Ports im IOmcu, und der Tester sendet dem Port kein
Kommando und keine Freigabe. Eine ausstehende Freigabe wird gesendet, sobald der Port wieder PWM
verwendet.

Ein Port ohne Pin kann nicht das Ziel sein: ein Slot von OUTPUTS, der GPIO 13
hält, lässt dem Port keinen. Der Tester behält dann die Standardausgänge,
was immer die Zeile sagt.

Auf Platinen ohne die PORT-Auswahl des Carriers zeigt die Servoprogrammierung
bei den Standardausgängen als Ziel (SERVO-TESTER auf OUTPUTS)
`Zum Programmieren muss das Servo am Programmierport angeschlossen sein.` und
`Tippe auf PORT und wähle einen PROG-PORT.`, und jedes
Bedienelement ist aus; das Home-Feld führt zurück zum Hub. Er verbindet auf PORT 1, PORT 2,
PORT 3 oder PORT 4, dem Port, den SERVO-TESTER nennt, mit dessen Pin.

![Die Standardausgänge sind das Ziel](img/de/servo-kst-target.png)


### Der Port auf dem rbmod-Carrier

Auf dem [rbmod-Carrier](Carrier-de.md#der-programmierport) mit einem IOmcu
ab Protokoll 4.48 kannst du den Port auch direkt in der Servoprogrammierung
wählen. Vor **VERBINDEN** öffnet ein Tipp auf den Kopf des Reiters SERVO,
links von **VERBINDEN**, **PROGRAMMIERPORT** mit
`J1-1 PROG-PORT`, `J1-2 PROG-PORT`, `J1-3 PROG-PORT` und
`J1-4 PROG-PORT`, J1 Positionen 1 bis 4 (GPIO 15, 14, 13 und 0 bei V2, 14, 13, 0 und 15 bei V1,
[Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)), und zeichnet J1 und J2 rechts
der Einträge, wie die untere Wand des Gehäuses sie zeigt, die Position des
gewählten Ports hervorgehoben
([Bildschirme: Die Ports neben einem Pin](Screens-setup-de.md#die-ports-neben-einem-pin)).
Der gewählte Eintrag setzt SERVO-TESTER, dieselbe
Einstellung wie die Einträge PROG PORT von **OUTPUTS**, und bleibt über
einen Neustart erhalten.

- Das Panel bittet den IOmcu um FUNC SERVO PWM auf dem gewählten Port und
  NONE auf den anderen drei. Das TARGET des IOmcu, die Portzeile des
  Hubs und die Endlagensuche von KST folgen, sobald der Port
  beim Auslesen SERVO PWM meldet. Bis dahin sendet der Tester keinen Befehl: an Stelle
  des Ports erreicht nichts die Servoausgänge.
- Der Kopf von KST nennt den Port über seiner Versorgung,
  `J1-2 PROG-PORT` über `5V FEST`; die Zeile PORT von Hitec lautet
  `J1-2 PROG-PORT  D-SERIE`. Ohne Port lauten beide
  `KEIN PROG-PORT GESETZT`.
- **VERBINDEN** ohne Port sagt
  `Zum Programmieren muss das Servo am Programmierport angeschlossen sein.`
  und `Tippe auf die PORT-Zeile und wähle einen Programmierport.`; mit einem
  IOmcu vor 4.48 lautet die zweite Zeile
  `Aktualisiere den IOmcu auf Protokoll 4.48 oder neuer, um einen Port zu wählen.`
- Die Liste öffnet nicht, solange SERVO oder MOTOR EIN ist oder das Einschalten
  angefordert ist, während eines Tests, eines Sweeps oder eines Endlagenlaufs,
  oder solange eine Servoprogrammierung einen Port hält. Die Zustandszeile sagt
  dann warum: `GESPERRT: SCHALTE AUS ODER WARTE, BIS TEST ODER SWEEP ENDET`.
- Solange J2-1 einen PWM-Ausgang trägt, lautet der Eintrag J1-4
  `J1-4 TEILT PWM-SLICE 0 MIT J2-1 (GPIO 1)` und lässt sich nicht auswählen;
  bei V1 ist GPIO 0 J1-3, und die Zeile nennt ihn.
- Die Ports laufen an den festen 5V von M7 auf GPIO 21. Der Puls des
  Testers geht nur hinaus, solange PROG 5V EIN zeigt; ein
  Endlagenlauf und ein Servotest sagen
  `PROG 5V AUS: START SCHALTET SIE EIN`, solange sie aus ist. Die
  Spannungsstufen eines Servotests erreichen den Port nicht: ein Test auf
  ihm sagt `PROG-PORTS LAUFEN MIT FESTEN 5V: KEINE STUFEN`.
- Für den Endlagenlauf steht PROG 5V für den PD mini: SUCHEN + PROGRAMMIEREN
  und SERVOPULSE werden mit PROG 5V EIN angeboten, und die
  Versorgungszyklen der Sitzung schalten GPIO 21. Mit PROG 5V AUS zeigt die
  Karte BEREIT von LIMIT RUN bei SERVO AUS `START SCHALTET EIN` auf ihrer Zeile
  PROG 5V, und SERVO EIN + START schaltet es ein; die Zeile zum PD mini erscheint
  nicht.
  Ein PD mini an den
  Servoschienen wird weder gefragt noch beobachtet: ihn während des Laufs
  ein- oder auszuschalten beendet nichts. Ein abgebrochener Lauf schaltet
  PROG 5V aus, nicht den PD mini.

## Der Port

| Zustand | Zeile auf dem Reiter SERVO | Der Port führt |
| --- | --- | --- |
| PWM, ein PD mini antwortet, sein Ausgang aus | `Tester nutzt GPIO 13 PROG-PORT 1. VERBINDEN stellt 5.0V und 1000mA ein.` | die Pulse des Testers |
| PWM, ein PD mini antwortet, sein Ausgang ein | dasselbe und `VERBINDEN schaltet den Ausgang 1s aus und wieder ein. Das Servo startet im Programmiermodus.` | die Pulse des Testers |
| PWM, kein PD mini | `Tester nutzt GPIO 13 PROG-PORT 1. Kein PD mini: Versorgung bleibt unverändert.` und in der Warnfarbe `Schalte die Servoversorgung aus und ein. Tippe 1s später auf VERBINDEN. Der Sync folgt 250ms danach.` | die Pulse des Testers |
| Verbinden | `Verbindung an GPIO 13 PROG-PORT 1 wird aufgebaut. PWM ist aus.` | 50ms keinen Puls, dann 100ms Low, dann die Einstiegssequenz |
| Die Versorgung aus, bei **VERBINDEN** mit eingeschaltetem Ausgang oder bei **VERLASSEN** nach einem Schreiben | `GPIO 13 PROG-PORT 1: Versorgung 1s aus. PWM ist aus.` | keinen Puls; die Leitung auf Low |
| Die Versorgung wieder an | `GPIO 13 PROG-PORT 1: Versorgung ein. 1s Wartezeit für den Servostart. PWM aus.` | die Leitung 1000ms auf Low, dann die Einstiegssequenz, oder PWM nach **VERLASSEN** |
| Programmieren | `GPIO 13 PROG-PORT 1 ist im Programmiermodus. PWM ist aus.` | nur Frames |
| Programmieren, die Versorgung gelesen | `GPIO 13 PROG-PORT 1 im Programmiermodus. PWM aus. 5.00V, 37mA.` | nur Frames |
| Arbeiten | `Vorgang läuft: 12 Frames.` | die Frames des laufenden Vorgangs |
| Arbeiten, ein Schreiben von Werten | `3 Register werden geschrieben. Gesendete Frames: 94.` oder `1 Register wird geschrieben. Gesendete Frames: 31.` | die Frames des Schreibens; die Zahl nennt die Register, die das Schreiben setzt |
| Arbeiten, ein Zurückspielen des Backups der Sitzung oder ein Lösen des Pairings | `Schreibvorgang läuft. Gesendete Frames: 12.` | die Frames des Schreibens; der IOmcu plant es allein, und das Panel hat keine Zahl |
| Arbeiten, der IOmcu plant | `Schreibreihenfolge wird vorbereitet. Noch kein Frame gesendet.` | nichts: ein IOmcu der Link-Version 4.14 plant ein Schreiben oder ein Zurückspielen vor seinem ersten Frame |
| Verlassen | `Programmiermodus wird verlassen. PWM ist noch aus.` | die Leitung auf Low für **WARTEZEIT VOR PWM**; kein Puls, bis der Port PWM meldet |

**VERBINDEN** beendet PWM am Port, richtet die verfügbare Servoversorgung
ein, führt die Einstiegssequenz aus und liest alle 32 Register aus. Während
eines Vorgangs oder der Wartezeit beim Verlassen heißt die Taste
**ABBRECHEN**, im Programmiermodus **VERLASSEN**.

Wo die Sitzung die Servoversorgung schaltet, die PROG 5V des Carriers oder
einen antwortenden PD mini, schaltet **VERBINDEN** sie ein und ist eine
Halte-Taste von 2s, mit der Überblendung von NETZTEIL EIN von Grün nach Rot
([Halte-Tasten](Screens-de.md#halte-tasten)). Die Sitzung
beginnt, wenn das Halten vollständig ist, der Finger liegt dann noch auf der
Taste; das Loslassen danach bewirkt nichts. Loslassen vor 2s sendet nichts
und zeigt `Halte 2s, um zu verbinden und die Versorgung des Ports
einzuschalten.` Ein Finger, der die Taste verlässt, eine verlorene Berührung
oder ein Port, der PWM verlässt, beendet das Halten. Das Verbinden geht im
Frame nach dem vollständigen Halten hinaus; ein dazwischen gefundener
Berührungsverlust nimmt es zurück. Auf dem rbmod-Carrier
verweigert eine Eingangsspannung unter 13,5V den Druck und beendet ein
laufendes Halten, mit der Eingangsspannung im Text
([Carrier, Die Eingangsversorgung](Carrier-de.md#die-eingangsversorgung)).
Für ein Servo, das der Bediener einschaltet, ohne PD mini, schaltet
**VERBINDEN** nichts ein und nimmt ein Tippen, das den Einstieg sofort
sendet. Die Taste ist grau, und ein Druck nennt den Grund im Alarmband und
sendet nichts, solange der Port keinen Pin hat oder ein anderer Grund vor
dem Start feststeht ([Tastenfarben](Screens-de.md#tastenfarben)). **VERLASSEN** nimmt ein Tippen; **ABBRECHEN** wirkt beim Aufsetzen.

![Ein laufender Vorgang](img/de/servo-kst-working.png)

Solange ein Schreiben, ein Zurückspielen oder ein Lösen des Pairings läuft,
zeigt der Reiter SERVO `Schreibvorgang läuft. Trenne die Verbindung nicht.` in der Warnfarbe, und
**ZURÜCKSPIELEN** nimmt keinen Tipp an. Der Vermerk dieses Schreibens liegt
auf der Karte oder im Speicher und wird nicht als
[unterbrochenes Schreiben](#ein-unterbrochenes-schreiben) gezeigt, bevor
das Schreiben ohne Ergebnis endet.

![Ein laufendes Schreiben](img/de/servo-kst-writing.png)

Solange der Port im Programmiermodus ist, bleibt die Überlagerung offen, und die Bedienelemente des Testers senden nichts an
den Port. Das Home-Feld öffnet PROGRAMMIERMODUS VERLASSEN; über einem
offenen Tastenfeld, einer Liste, einer Warnung oder der
Buchstabentastatur schließt es zuerst dieses Feld. **STOP** im Band
wirkt weiterhin. Das Verlassen der Seite KST lässt
den Port, wie er ist; jede andere SERVO-Seite öffnet bis **VERLASSEN**
wieder KST.

| **VERBINDEN** endet mit | Bedeutung |
| --- | --- |
| `Dieser PROG-PORT hat keinen Pin: Gib ihm einen auf OUTPUTS.` | der IOmcu hat beim Start der Sitzung keinen Pin für den Port |
| `PROG-PORT 1 HAT KEINEN PIN: SETZE EINEN AUF OUTPUTS`, beim Drücken | der Port hat keinen Pin, oder ein Slot von OUTPUTS hält ihn; **VERBINDEN** ist grau und die Zeile PORT der Karte BEREIT rot mit `PORT OHNE PIN` |
| `Diesen Port hat der IOmcu nicht: Tippe auf PORT und wähle einen anderen.` | der IOmcu hat weniger Ports als den angefragten |
| `Programmierspannung oder -strom überschreitet die SUPPLY-Grenzen.` und `Senke den Wert unter WEITERES oder erhöhe die Grenze. Es wurde nichts übernommen.` | PROGRAMMIERSPANNUNG liegt über der Spannungsgrenze des SUPPLY-Bildschirms oder STROMBEGRENZUNG über seiner Stromgrenze; nichts wird gesendet |
| `SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.` | SERVO oder MOTOR ist EIN oder das Einschalten ist angefragt; der IOmcu lehnt dasselbe von sich aus mit `Der Port ist belegt: Beende Ausgang, Programmierung oder Update, oder trenne die Plusader des BEC.` ab |
| `Das Netzteil kann diese Spannung oder diesen Strom nicht: Senke den Wert unter WEITERES.` | die Spannung liegt über 8,4V, die Stromgrenze außerhalb 50 bis 3000mA, oder die Spannung, mit der die Session läuft, liegt weniger als 0,7V unter der Eingangsspannung des PD mini; die Versorgung wird nicht geändert |
| `Die Versorgung liegt unter 4.8V, zu wenig zum Programmieren: Stelle mindestens 4.8V ein.` | die Programmierspannung oder die Spannung eines Ausgangs, der ein ist, liegt unter 4,8V; die Versorgung wird nicht geändert. Bei einem Ausgang, der ein ist und unter 4,8V gesetzt ist, sendet das Panel nichts an den IOmcu |
| `Die Versorgung hat nicht innerhalb von 3000ms geschaltet. Prüfe die Versorgung.` | der PD mini las nicht wie angefragt; der Port ist wieder in PWM, und ein Ausgang, den dieses **VERBINDEN** eingeschaltet hat, ist wieder aus |
| `Der IOmcu ist noch von vorhin gestoppt: Drücke STOP, dann halte ihn 2s.` | der Link war 200ms still, und der Failsafe hat ausgelöst (FEHLER 01). Ein Schreiben von CLEAR hebt ihn auf, und das Panel schreibt es an vier Stellen ([Arm-Latch](Safety-de.md#arm-latch)); auf diesem Bildschirm ist es das Lösen von STOP. Ein Neustart des IOmcu kann FEHLER 01 ausgelöst lassen |
| `Der IOmcu des Servo Moduls ist noch gestoppt: Schalte auf LIVE ein und wieder aus.` | der Port gehört zum Servo Modul, und der Failsafe des IOmcu im Modul ist ausgelöst, oder er vertraut seinem Heartbeat nicht. Das Modul schreibt CLEAR nur beim Einschalten; das Lösen von STOP löscht den Failsafe des eigenen IOmcu des Prüfstands. Solange die Sitzung den Port belegt, lehnt das Panel das Einschalten ab, und die Zeile lautet `Der IOmcu des Servo Moduls ist noch gestoppt: Tippe erst auf VERLASSEN, halte SERVO EIN auf LIVE, dann SERVO AUS.`; auf den Seiten ESC WIRE und YGE `Modul gestoppt: Tippe auf ZURÜCK oder PIN ZURÜCK, schalte auf LIVE ein und wieder aus.` Der Chip FEHLER im Band zeigt den IOmcu des Prüfstands, nicht den des Moduls |
| `Der IOmcu bekommt keinen Heartbeat (FEHLER 10): Prüfe STOP-Taster und Heartbeat-Leitung.` | der IOmcu vertraut dem Heartbeat nicht (das Band zeigt FEHLER 10). Der Fehler endet, sobald die Heartbeat-Leitung wieder Flanken zeigt, nicht durch STOP |
| `Der IOmcu ist gestoppt (HWSTOP): Löse den STOP-Taster oder prüfe seine Leitung.` | dasselbe mit SETUP > PANEL > Hardware-STOP auf EIN, wo das Band HWSTOP zeigt |

![Ein Port ohne Pin](img/de/servo-kst-nopin.png)

### Der Versorgungszyklus

Ein KST- oder Chaservo-Servo tritt nur in den Programmiermodus ein, wenn
der Sync der Einstiegssequenz nach einem Einschalten kommt, und es handelt
nach einem geschriebenen Wert erst ab seinem nächsten Einschalten. Ein
Chaservo, als V6 gelesen, zeigte beides am Prüfstand (2026-10-16):

| Ausgangslage | Ergebnis |
| --- | --- |
| Das Servo im Leerlauf, der Ausgang des PD mini an mit 5,00V | **VERBINDEN** nahm den Port; **ALLES AUSLESEN** las nichts: `Servo nicht im Programmiermodus.` |
| Der Ausgang aus, **VERBINDEN** schaltet ihn ein | das Servo trat in den Programmiermodus ein; alle 32 Register gelesen |
| LEFT ANGLE und RIGHT ANGLE geschrieben und geprüft, **VERLASSEN** | das Servo folgte keinem PWM: das Servohorn blieb bei Pulsen von 1000us und 2000us innerhalb von 0,6deg |
| Der Ausgang 4s oder länger aus, dann an | das Servo folgte PWM mit den geschriebenen Werten: etwa 52deg Weg; der Weg vor dem Schreiben ist nicht gemessen |
| Die alten Werte zurückgeschrieben, der Ausgang aus und an | etwa 149deg Weg |

Das Panel schaltet die Versorgung deshalb aus und ein, soweit es sie
steuern kann. Die folgende Tabelle beschreibt den PD mini. Auf dem
rbmod-Carrier schalten dieselben Zyklen die feste 5V-Versorgung der Ports:

| Schritt | Ein PD mini antwortet, sein Ausgang an | Ein PD mini antwortet, sein Ausgang aus | Kein PD mini |
| --- | --- | --- | --- |
| **VERBINDEN** | der Ausgang 1000ms aus, an mit der niedrigeren der zwei Spannungen und der niedrigeren der zwei Stromgrenzen, die Leitung 1000ms auf Low, dann die Einstiegssequenz | der Ausgang an, die Leitung 1000ms auf Low, dann die Einstiegssequenz | die Einstiegssequenz 250ms nach dem Tippen: 50ms ohne Puls, 100ms Low, 100ms der Low-Leitung des Einstiegs. Der Bediener schaltet das Servo kurz davor ein |
| **VERLASSEN** nach einem Schreiben, Zurückspielen oder Lösen des Pairings | der Ausgang 1000ms aus, an, die Leitung 1000ms und dann für **WARTEZEIT VOR PWM** auf Low, dann PWM | kommt nicht vor: **VERBINDEN** schaltet den Ausgang ein | der Port kehrt zu PWM zurück; die Werte wirken, nachdem der Bediener die Servoversorgung aus- und wieder eingeschaltet hat |
| **VERLASSEN** ohne Geschriebenes | der Port kehrt nach **WARTEZEIT VOR PWM** zu PWM zurück; die Versorgung bleibt, wie sie ist | dasselbe | dasselbe |
| Ein Schreiben | kein Zyklus: das Rücklesen läuft im Programmiermodus | dasselbe | dasselbe |

Ohne PD mini nennt die Zeile unter dem Zustand den Schritt:
`Schalte die Servoversorgung aus und ein. Tippe 1s später auf VERBINDEN. Der Sync folgt 250ms danach.` Der Port versucht den Einstieg einmal und
wiederholt ihn nicht. Der Sync geht 250ms nach dem Tippen, ein Tippen 1s
nach dem Einschalten legt ihn also 1250ms nach das Einschalten, nahe an die
1000ms, die der Port einem selbst eingeschalteten Servo lässt. Wie lange
nach einem Einschalten ein Servo den Sync noch annimmt, ist nicht gemessen:
das Chaservo des Prüfstands nahm ihn 1000ms danach, ein KST-Servo an der
Karte des Herstellers etwa 3s danach.

Nach einem Schreiben trägt die Meldung eine zweite Zeile: mit PD mini
`Die Werte werden nach VERLASSEN wirksam: Die Versorgung wird 1s aus- und wieder eingeschaltet.`,
ohne ihn `Die geschriebenen Werte werden erst nach Aus- und Einschalten der Servoversorgung wirksam.`
PROGRAMMIERMODUS VERLASSEN nennt dasselbe, und die Meldung danach sagt,
was geschah: `Der Port ist wieder im Testermodus.` und
`Versorgung 1s aus- und eingeschaltet. Die geschriebenen Werte sind wirksam.`, oder
ohne PD mini noch einmal den Hinweis.

![VERBINDEN mit eingeschaltetem Ausgang](img/de/servo-kst-supply-on.png)
![Die 1s aus](img/de/servo-kst-cycling.png)
![Ein Schreiben mit PD mini](img/de/servo-kst-written-supply.png)
![VERLASSEN nach einem Schreiben mit PD mini](img/de/servo-kst-leave-cycle.png)
![Zurück in PWM nach dem Zyklus](img/de/servo-kst-left-cycled.png)
![VERLASSEN nach einem Schreiben ohne PD mini](img/de/servo-kst-leave-note.png)
![Zurück in PWM ohne PD mini](img/de/servo-kst-left-note.png)

**ABBRECHEN**, **STOP**, ein Einschalten oder ein Wechsel von **SERVO-TESTER** in
den 1000ms aus beendet **VERBINDEN** dort: kein Einstieg folgt, und der
Ausgang bleibt aus. **ABBRECHEN** sagt
`Der Versorgungszyklus wurde gestoppt, der PD mini ist aus: Schalte ihn auf SUPPLY ein.`,
an den Ports des Carriers
`Der Versorgungszyklus wurde gestoppt, PROG 5V ist aus: Halte VERBINDEN 2s, das schaltet ein.`, am Port eines
Servo Moduls
`Der Versorgungszyklus wurde gestoppt, die Schiene des Servo Moduls ist aus: Halte VERBINDEN 2s.`;
**STOP** sagt seine eigene Zeile. **NETZTEIL AUS**, **PROG 5V AUS** oder das
**AUS** eines Servo Moduls beendet **VERBINDEN** zu jeder Zeit genauso:
`Versorgung nach VERBINDEN ausgeschaltet, sie bleibt aus. Verbinde noch einmal.`
Ein Link, der in den 1000ms aus verloren geht, sendet danach nichts, und der
Ausgang bleibt aus.
**ABBRECHEN** oder **STOP** im Zyklus von **VERLASSEN** beendet die Sitzung
mit ausgeschaltetem Ausgang.

![Ein Zyklus, durch ABBRECHEN beendet](img/de/servo-kst-cycle-cut.png)

Die Ausschaltzeit von 1000ms ist das obere Ende einer Schätzung von
500ms bis 1000ms. Gemessen wurden nur Ausschaltzeiten von 4s und mehr.

### Der Signalpegel

Der Signalpin des Servos ist ein GPIO (General-Purpose Input/Output) eines
Mikrocontrollers. Der High-Pegel seiner Antwort ist höchstens 5V und
typisch 3,3V. Der Pegel ist nicht gemessen. GPIO 13 ist für 5,5V
spezifiziert, solange IOVDD (die Ein-/Ausgangsversorgung) des IOmcu
auf 3,3V liegt (`hardware/docs/IOBoard.md`, Pin ratings); der Port hat
deshalb keinen Pegelwandler und keine Klemmung.

Ohne Versorgung des IOmcu ist GPIO 13 für 3,63V spezifiziert. Ein
Servo, das die Leitung mit 5V treibt, während der IOmcu aus ist,
überschreitet diesen Wert. Was der Pin des Servos im Leerlauf bei
ausgeschaltetem Prüfstand tut, ist nicht gemessen.

Schalte den IOmcu vor der Servoversorgung ein. Speise das Servo nicht aus
einer externen Versorgung, solange der Prüfstand ausgeschaltet ist.

## Die Versorgung

Solange der Tester den Port steuert, öffnet **WEITERES** die Einstellungen
für **VERBINDEN**. Spannung und Strombegrenzung gelten für den PD mini auf
Platinen ohne die feste 5V-Versorgung des Carriers. **WARTEZEIT VOR PWM**
gilt auch auf dem Carrier.

![Was VERBINDEN stellt](img/de/servo-kst-options.png)

| Eintrag | Bereich | Vorgabe | Wirkung |
| --- | --- | --- | --- |
| PROGRAMMIERSPANNUNG | 4,8 bis 6,0V in 0,1V; bis 8,4V mit HV-SERVO ein | 5,0V | die Versorgungsspannung des Servos im Programmiermodus |
| STROMBEGRENZUNG | 50 bis 3000mA | 1000mA | die Stromgrenze der Versorgung während des Programmierens |
| WARTEZEIT VOR PWM | 0 bis 10.000ms | 100ms | die Zeit, die der Port seine Leitung zwischen **VERLASSEN** und dem ersten Puls auf Low hält |

Jeder Eintrag öffnet das Tastenfeld mit seinem Bereich. Ein Wert
außerhalb des Bereichs wird nicht übernommen. Alle drei werden mit den
SERVO-Einstellungen gespeichert.

**VERBINDEN** schaltet einen Ausgang, der aus ist, mit den zwei Werten ein,
und die Sitzung beginnt 1000ms, nachdem der PD mini EIN meldet. Bei einem
Ausgang, der ein ist, läuft die Sitzung mit der niedrigeren der zwei
Spannungen und der niedrigeren der zwei Stromgrenzen: eine Spannung über
der Programmierspannung wird auf sie gesenkt, eine Stromgrenze über
STROMBEGRENZUNG auf diese, und keine wird angehoben. Das Verlassen des
Programmierens stellt einen Wert, den **VERBINDEN** gesenkt hat, nicht von
selbst wieder her: SERVO fragt zuerst (unten).

Der Port programmiert bei 4,8V oder mehr. Die Versorgungsspannung, die
ein Servo zum Speichern eines Registers braucht, ist nicht gemessen. Ist ein Ausgang mit weniger als 4,8V eingeschaltet, wird dort nicht
programmiert; der Ausgang bleibt unverändert. Erhöhe zuerst die Spannung. Ein PD mini, dessen Eingangsspannung unter 5,5V liegt, gibt keine
4,8V, und an ihm beginnt keine Sitzung.

Auf Platinen, auf denen der Port den PD mini nutzt, bleiben dessen
Sollwerte für den Port reserviert, solange dieser nicht in PWM ist. Der IOmcu lehnt jede Änderung der Spannung und der Stromgrenze
und jedes Einschalten ab; ein Ausschalten nimmt er an. Der
SUPPLY-Bildschirm zeigt dasselbe: die Sollwerte, die Schieber, die
Schritte und **NETZTEIL EIN** sind gedimmt und nehmen keinen Druck,
**NETZTEIL AUS** und **SPITZENWERTE ZURÜCKSETZEN** arbeiten, ein Druck auf
die Zeile PD MINI der Karte BEREIT, solange sie EIN liest, schaltet den
Ausgang aus,
und die Karte MODUS des SUPPLY-Bildschirms zeigt `Servoprogrammierung.`. Die
Grenzen in den Einstellungen des SUPPLY-Bildschirms bleiben editierbar;
eine unter den Sollwert gesenkte Grenze begrenzt diesen erst wieder,
wenn der Port in PWM ist.

Nach der Rückkehr zu PWM bleiben die Sollwerte des Ports auf SUPPLY
wirksam, solange der Ausgang eingeschaltet bleibt. Die
vorherigen Sollwerte kehren zurück, sobald eine Netzteilabfrage sowohl den
Port als freigegeben als auch den Ausgang als aus meldet. Endet die Sitzung
mit ausgeschaltetem Ausgang, geschieht dies sofort; bleibt er nach
VERLASSEN an, erst beim nächsten Ausschalten.

Eine automatische Rückkehr erfolgt nicht, solange NETZTEIL EIN gehalten
wird oder eine Rückfrage oder HV-Warnung auf SERVO offen ist. Ändert sich
nach der Freigabe ein Sollwert durch Tippen, eine gesenkte Grenze oder
einen Servotest, bleibt der neue Wert erhalten. Die früheren Werte werden
dann verworfen.

Ein Verlassen, das den Ausgang bei den Sollwerten des Ports eingeschaltet
lässt, während die Sollwerte von vor der Sitzung andere sind, lässt SERVO
fragen, sobald der Port in PWM ist: `Netzteil-Sollwerte 5.50V 2.00A am eingeschalteten Ausgang wiederherstellen?`, unter NETZTEIL IST
EINGESCHALTET, mit der Änderung jedes abweichenden Sollwerts.

- **JA** gibt dem eingeschalteten Ausgang beide Sollwerte von vor der
  Sitzung. Eine Spannung, die von 6,0V oder darunter über 6,0V steigt,
  öffnet zuerst NUR HV-SERVOS, wie eine getippte; **2s HALTEN ZUM
  ÜBERNEHMEN** gibt beide, ABBRECHEN behält die des Ports.
- **NEIN** behält die Sollwerte des Ports; die von vor der Sitzung kommen
  beim nächsten Ausschalten zurück, wie oben.

Die Frage kommt einmal je Verlassen und nicht: solange ein Programmier-Port
das Netzteil hält; unter Tastenfeld, Liste, Warnung oder einer anderen
Frage von SERVO oder dem Halten von NETZTEIL EIN, auf die sie wartet;
nachdem der Ausgang zwischen dem Verlassen und der Frage ausging, ein
Fehler ihn ausschaltete oder ein STOP kam; innerhalb eines Endlagenlaufs,
dessen Lesesitzung durch dasselbe Verlassen geht; wenn sich seitdem ein
Sollwert änderte; oder wenn die Sollwerte von vor der Sitzung, auf die
SUPPLY-Grenzen gehalten, denen des Ports gleichen. Nur ein Verlassen
fragt. Jedes andere Ende des Haltens eines Ports am Netzteil fragt nichts:
PORT FREIGEBEN, ein STOP,
ein Fehler, ein verlorener Link, ein Neustart des Panels oder des IOmcu,
ein Port, den der IOmcu ohne Verlassen zurückgibt, und Ports, die auf ihre
eigene Versorgung wechseln (PROG_SUPPLY des rbmod-Carriers), während eine
Sitzung den PD mini hält. Bei eingeschaltetem Ausgang bleiben die Sollwerte
der Sitzung dann bis zum nächsten Ausschalten. Die eigene Angabe der Page
SUPPLY, dass ein Port sie hält (`LINK_SP_PORT`), kann einen Lesevorgang
nach der des Programmierers enden; die Frage kommt dann bei ihrem Ende, und
nur nach einem Verlassen. Ein Port, der das
Netzteil nimmt, ein angefordertes Ausschalten (NETZTEIL AUS eingeschlossen)
oder ein Ausgang, der ausgeht, während sie steht, schließt sie, bevor der
Ausgang aus liest. Sie steht nur auf SERVO: ein Verlassen, während eine andere Seite
angezeigt wird, wird erfragt, sobald SERVO wieder angezeigt wird und der
Ausgang noch eingeschaltet ist, und das Verlassen von SERVO verwirft die
Frage wie NEIN. Der [Hitec-Programmierer](HitecProgrammer-de.md#verlassen)
fragt ebenso.

![Die Frage nach dem Verlassen](img/de/servo-hitec-restore-ask.png)

Eine AUS-Anforderung wird sofort als aus gemeldet. Ab IOmcu-Protokoll 4.31
wartet **NETZTEIL AUS** auf das Ende eines laufenden Schreibvorgangs in den
Servospeicher, höchstens 10.000ms, bevor der Befehl den PD mini erreicht.
Ein älterer IOmcu wartet nicht auf den gesamten Schreibvorgang. **STOP**,
Heartbeat-Verlust und Verbindungsverlust warten nicht auf das Schreiben:
Der Port bricht es ab, lässt aber einen bereits übertragenen Frame noch
enden, innerhalb von 12ms. Der eigene Schutz des PD mini wird nicht
verzögert. Wie lange seine Ausgangsspannung nach dem Aus-Befehl zum
Abfallen braucht, ist nicht gemessen.

![Die Tastatur für die Spannung](img/de/servo-kst-voltage.png)
![Die Tastatur für das Warten](img/de/servo-kst-wait.png)

Eine Spannung über 6,0V braucht **HV-SERVO** in der Liste OPTIONEN
von TEST; ohne es endet die Tastatur bei 6,0V. Mit ihm öffnet ein Wert
über 6,0V die Warnseite der Hochspannungs-Einstellung des
SERVO-Bildschirms, und **2s HALTEN ZUM ÜBERNEHMEN** übernimmt ihn.
Das Ausschalten von **HV-SERVO** setzt eine Programmierspannung über 6,0V
auf 5,0V zurück.

Eine Spannung über 6,0V wird nicht gespeichert. Die SERVO-Einstellungen
halten für sie 6,0V, und ein gespeicherter Wert über 6,0V, von der
Einstellungsseite oder aus einer Einstellungsdatei, wird als 6,0V geladen
und so gespeichert, mit **HV-SERVO** ein oder aus. Der Programmierer liest
die Einstellungen beim Öffnen und bei jedem Betreten des SERVO-Bildschirms,
solange kein Port gehalten wird, und wenn das Panel unter einem gehaltenen
Port startet: jedes davon beginnt bei 6,0V oder darunter, und eine Spannung
darüber braucht erneut die Warnseite und ihr Halten von 2s. Eine Sitzung,
die ihren Port hält, behält die Spannung, mit der sie begonnen hat.

![Eine Programmierspannung über 6,0V](img/de/servo-kst-hv.png)

Antwortet ein PD mini, nennt die Zustandszeile vor **VERBINDEN** die Werte
und im Programmiermodus die gemessene Ausgangsspannung und den gemessenen
Strom. Der SUPPLY-Bildschirm und die Zeile der Versorgung auf der Karte
BEREIT folgen dem, was der Port gestellt hat.

![Ein PD mini antwortet](img/de/servo-kst-supply.png)
![Die Versorgung im Programmiermodus](img/de/servo-kst-supplied.png)
![VERBINDEN nach 1s des Haltens](img/de/servo-kst-connect-hold.png)

Ohne PD mini werden die Spannung und die Stromgrenze gespeichert und nicht
angewendet. **WARTEZEIT VOR PWM** wendet ein IOmcu ab Link-Version 4.15
beim [Verlassen](#verlassen) an, mit und ohne PD mini, und nach dem
Versorgungszyklus eines **VERLASSEN** einer ab 4.30.

## Reiter SERVO

![Ein gelesenes Servo](img/de/servo-kst-read.png)

| Zeile | Taste | Wirkung |
| --- | --- | --- |
| Kopf: Port und Versorgung | **VERBINDEN** (2s halten, wo es eine Versorgung einschaltet), **ABBRECHEN**, **VERLASSEN**, 260px | nimmt den Port, beendet den laufenden Vorgang, [gibt den Port zurück](#verlassen) |
| SERVO | **ALLES AUSLESEN** | liest die 32 Register, jedes, bis 3 von höchstens 5 Lesungen übereinstimmen |
| TYP | `--`, `V6?`, `V8?`, **V6**, **V8** | [der Servotyp](#der-servotyp), den der Bediener setzt; `V6?` ist die Vermutung aus 20k_sel |
| DATEIEN | **WÄHLEN** | [speichert die Werte des Servos auf die Karte und lädt eine Datei](#servodateien) |
| WEITERES | **WÄHLEN** | in PWM [was VERBINDEN stellt](#die-versorgung); im Programmiermodus [PRÜFEN, ÄNDERUNGEN VERWERFEN und, bei KST EXPERT MODE EIN, PAIRING LÖSEN](#weiteres) |
| ZURÜCKSPIELEN | **WÄHLEN** | [schreibt ein Backup zurück](#zurückspielen) |
| (keine Beschriftung) | **n WERTE SCHREIBEN**, **1 WERT SCHREIBEN** | [schreibt die geänderten Werte nach 2s Halten](#schreiben) |

Die erste Zeile des Kopfs nennt den Port und sein GPIO,
`GPIO 13 PROG-PORT 1`; ohne Port lautet sie `KEIN PROG-PORT GESETZT` in
der Warnfarbe. Die zweite Zeile ist die Versorgung: mit einem antwortenden
PD mini `PD MINI  5.0V 1000mA`, die Spannung und die Stromgrenze, die
**VERBINDEN** stellt; `5V FEST` an PROG 5V des Carriers;
`VERSORGUNG UNVERÄNDERT`, wo der Bediener das Servo versorgt. Eine Zeile,
deren Taste abgedunkelt ist, nimmt keinen Tipp an:
**DATEIEN** außerhalb des Programmiermodus und solange das Servo unklar
ist, **ZURÜCKSPIELEN**, solange ein Vorgang läuft, **n WERTE SCHREIBEN**
ohne Änderung.

Die Zahlen auf dem Bildschirm haben in beiden Sprachen einen Dezimalpunkt:
`5.0V`. Diese Seite schreibt Zahlen im Text mit Komma.

Die Hinweise folgen 8px unter den Zeilen untereinander: der Zustand des
Ports, der Servotyp oder was der Zustand verlangt, was bis zu seiner
Erledigung stehen bleibt, und der Name der Backup-Datei der Sitzung. Die
letzte Meldung steht in der untersten Zeile, ihre letzte Zeile 8px über dem
Fuß der Karte. Eine Meldung in der Warnfarbe ist eine Ablehnung oder ein
Ergebnis, das einen zweiten Blick braucht; eine in der Gefahrenfarbe sagt,
dass der Inhalt des Servos unklar ist.

Hinweise, die mehr Zeilen brauchen, als die Karte über der Meldung hat,
nehmen weitere Seiten, deren letzte Zeile jeweils der Seitenzahl bleibt.
Die Seitenzahl, `1/2` oder `2/2`, steht am rechten Rand über der Meldung;
ein Tippen auf die Hinweise zeigt die nächste Seite, nach der letzten
wieder die erste. Ein Hinweis, der in die freien Zeilen einer
Seite nicht passt, beginnt die nächste.

![Die Hinweise eines Servos mit gemischten Werten, Seite 2](img/de/servo-kst-journal-p2.png)

Endet die Sitzung durch Verbindungsverlust, einen Neustart des IOmcu oder
die Rückkehr des Ports zu PWM, verschwinden Meldungen zu ihrem bisherigen
Zustand: `Alle 32 Register ausgelesen.`, `KST004 geladen.`, der Vergleich
einer Datei mit dem Servo, eine abgelehnte Änderung und ausstehende
Änderungs- oder Ladevorgänge. Meldungen über abgeschlossene Ereignisse
bleiben erhalten: Schreiben und Prüfung, gespeicherte oder abgelehnte
Dateien, das Ende eines Vorgangs und alle Meldungen in der Gefahrenfarbe.

### Ein Servo mit unbekanntem Layout

Der IOmcu vergleicht das Abbild mit dem Layout des bekannten Servos,
seinem Fingerprint. Ein Abbild, das nicht passt, wird gezeigt und nie
geschrieben: die Zeilen zum Ändern und **n WERTE SCHREIBEN** sind aus und
nehmen keinen Tipp an, der Reiter behält `Nur Lesen: Der Prüfstand kennt diesen Servotyp nicht.`, und **PAIRING LÖSEN** wird abgelehnt. **ALLES AUSLESEN**, das Speichern in eine Datei und
**PRÜFEN** arbeiten. Eine Datei wird nicht geladen.

![Ein Servo, das nicht zum Fingerprint passt](img/de/servo-kst-readonly.png)

## Ändern

Ein Wert wird in einem Entwurf auf dem Panel geändert. Vor
[**n WERTE SCHREIBEN**](#schreiben) erreicht nichts das Servo. Vor einem
Wert, der von dem des Servos abweicht, steht ein `*` in Cyan. Unter den Zeilen von ABSTIMMEN, PULS und
FAILSAFE steht nach dem eigenen Hinweis des Reiters der Hinweis, den die
Hitec-Programmierung teilt: `Tippe zum Ändern auf einen Wert. * markiert
Änderungen. n WERTE SCHREIBEN schreibt sie.` n WERTE SCHREIBEN steht in
der Fußzeile unter jedem Reiter.

![Geänderte Werte auf ABSTIMMEN](img/de/servo-kst-tune.png)

Tippe auf einen Zahlenwert, um die Tastatur zu öffnen. Ihr Bereich folgt
den harten Grenzen des aktuellen Entwurfs. Werte außerhalb dieses Bereichs
lassen sich nicht eingeben. STRETCH öffnet eine Liste der 6 bestätigten Faktoren. Ein
EIN/AUS-Wert wechselt beim Tipp. DEAD BAND und NEUTRAL haben Minus- und
Plustasten: ein Rohzähler je Tipp, gehalten nach 0,45s 8 Zähler je
Sekunde und nach weiteren 1,8s 30 je Sekunde.

![Die Tastatur mit dem Bereich, den die Limits annehmen](img/de/servo-kst-keypad.png)
![Die Stretch-Liste](img/de/servo-kst-stretch.png)
![MAX. DUTY unter dem Finger](img/de/servo-kst-row-down.png)

### ABSTIMMEN

DEAD BAND, BOOST und STRETCH erscheinen nur bei
[KST EXPERT MODE](#expertenmodus) EIN.

| Zeile | Registerfeld | Hartes Limit |
| --- | --- | --- |
| DEAD BAND | Dead Band, µs | der Bereich des Felds |
| MAX. DUTY | Max. Duty, % | 10 bis 98% |
| BOOST | Boost, µs | höchstens 3000µs |
| STRETCH | Stretch, Faktor | x1 bis x32; die 2 übrigen Codes werden nicht angeboten |
| SOFT START | Soft_Start, EIN oder AUS | keines |
| TEMPOGRENZE | spd_sel, EIN oder AUS | EIN braucht TEMPO ab 5% |
| TEMPO | SPD, % | höchstens 100%; mindestens 5%, solange TEMPOGRENZE EIN ist |

### PULS

![Der Reiter PULS](img/de/servo-kst-pulse.png)

| Zeile | Registerfeld | Hartes Limit |
| --- | --- | --- |
| NEUTRAL | Neutral, µs | 1360 bis 1640µs; 100µs oder mehr von jedem Endpunkt |
| PULSE LOWER | Pulse Lower, µs | 500µs oder mehr; 100µs oder mehr unter NEUTRAL; 400µs oder mehr unter PULSE UPPER |
| PULSE UPPER | Pulse Upper, µs | 2500µs oder weniger; 100µs oder mehr über NEUTRAL |
| LEFT ANGLE | Left Angle, die Zahl des Hersteller-Tools | nicht 0 |
| RIGHT ANGLE | Right Angle, die Zahl des Hersteller-Tools | nicht 0 |
| REVERSION | Reversion, EIN oder AUS | keines |

Die Umrechnung von NEUTRAL zwischen Register und µs ist eine Anpassung an
3 Werte und um etwa 1µs unsicher. Der Reiter sagt zu den beiden Winkeln
`LEFT ANGLE, RIGHT ANGLE: Rohwerte des Servos. Die Einheit ist unbekannt.` Die Bildschirme
schreiben `us` für µs: ihre Schrift hat kein Mikro-Zeichen.

### FAILSAFE

![Der Reiter FAILSAFE](img/de/servo-kst-failsafe.png)

| Zeile | Registerfeld | Hartes Limit |
| --- | --- | --- |
| BEWEGEN BEI SIGNALVERLUST | Allow Uncont, EIN oder AUS | keines |
| POSITION | Uncontrolled Pos, µs | 500 bis 2500µs und innerhalb PULSE LOWER bis PULSE UPPER |
| NACH | Uncontrolled Time, s | 0,4 bis 13,0s |

Die Limits sind die Konstanten aus `protocols/kst/include/kst_limits.h`, geprüft
in `protocols/kst/kst_limits.c`; das Panel hält keine eigenen. Das untere Limit von MAX. DUTY und die 5% von TEMPO sind
Festlegungen, keine Messwerte eines Servos.

### Ein Wert, den ein hartes Limit ablehnt

Ein Tipp, der ein hartes Limit verletzen würde, ändert nichts und nennt das
Limit.

![Ein abgelehnter Schalter](img/de/servo-kst-hard.png)

### Ein Wert, der einen zweiten Blick braucht

Ein Wert innerhalb der harten Limits, der ein weiches Limit verletzt, öffnet
ÄNDERUNG PRÜFEN mit der Zeile des Felds und einer Zeile je Limit. Die Zeile
des Felds zählt vom Wert des Servos, nicht von einer Änderung davor: `MAX.
DUTY: 96 -> 97%` ist der Wert, den das Servo hält, der neue Wert und die
Einheit. **2s HALTEN ZUM ÜBERNEHMEN** übernimmt ihn;
**ABBRECHEN** oder ein Finger, der von der Taste rutscht, lässt den
Entwurf, wie er war.

Eine Bestätigung gilt für den bestätigten Wert. Änderst du das Feld später
weiter vom Servo-Wert weg oder auf dessen andere Seite, erscheint die
Rückfrage erneut. Nach bestätigten 97% fragt 98% erneut und zeigt
`MAX. DUTY: 96 -> 98%`; die anschließende Rückkehr zu 97% fragt nicht.
Schreiben, Auslesen und **ÄNDERUNGEN VERWERFEN** heben alle Bestätigungen
auf.

![Ein weiches Limit](img/de/servo-kst-soft.png)

| Bedingung | Warnung |
| --- | --- |
| MAX. DUTY über dem des Servos | `Ein höherer Wert für MAX. DUTY erhöht Blockierstrom und Erwärmung.` |
| MAX. DUTY unter 50% | `Ein niedriger MAX. DUTY-Wert schwächt das Servo. Es hält das Ruder eventuell nicht.` |
| BOOST über dem des Servos | `Ein höherer BOOST-Wert kann Brummen und Erwärmung verursachen.` |
| STRETCH über dem des Servos | `Ein höherer STRETCH-Wert kann das Servo zum Schwingen bringen.` |
| SOFT START ausgeschaltet | `Ohne SOFT START bewegt sich das Servo beim Einschalten ruckartig.` |
| TEMPOGRENZE eingeschaltet | `Tempogrenze aktiv. Das Servo bewegt sich mit dem eingestellten Tempo.` |
| TEMPO unter 30% bei TEMPOGRENZE EIN | `Ein zu langsames Servo kann zum Kontrollverlust über das Modell führen.` |
| DEAD BAND unter dem des Servos | `Ein kleiner DEAD BAND-Wert kann Pendeln und Erwärmung verursachen.` |
| DEAD BAND unter 1,0µs | `Sehr kleiner DEAD BAND-Wert. Pendeln und Erwärmung sind wahrscheinlich.` |
| BEWEGEN BEI SIGNALVERLUST eingeschaltet | `Ohne Signal fährt das Servo auf die Failsafe-Position.` |
| POSITION mehr als 300µs von NEUTRAL, BEWEGEN BEI SIGNALVERLUST EIN | `Die Failsafe-Position liegt weit von der Mitte entfernt.` |
| NACH unter 1,0s | `Kurze Aussetzer lösen die Failsafe-Bewegung aus.` |
| ein Endpunkt weniger als 300µs von NEUTRAL | `Endpunkt nah an NEUTRAL. Auf dieser Seite bleibt wenig Weg.` |
| ein Endpunkt mehr als 100µs von dem des Servos | `Endpunkt geändert. Dadurch ändert sich auch der Servoweg je Knüppelbewegung.` |
| NEUTRAL mehr als 20µs von dem des Servos | `Die Mitte verschiebt sich. Eine Seite kommt näher an den mechanischen Anschlag.` |
| REVERSION geändert | `Drehrichtung umgekehrt. Prüfe vor dem Flug alle Ruder.` |
| ein Winkel über dem des Servos | `Mehr Weg kann das Servo gegen den Anschlag fahren und durchbrennen lassen.` |
| ein Winkel unter 50 | `Kleiner Winkel. Voller Knüppelweg ergibt nur wenig Servoweg.` |
| DEAD BAND unter 1,0µs bei STRETCH über x1 | `Ein kleiner DEAD BAND-Wert und mehr Gain können Schwingungen verursachen.` |
| MAX. DUTY über 90% bei einem Winkel über dem des Servos | `Hoher Wert für MAX. DUTY und mehr Weg: Blockieren kann das Servo zerstören.` |

„Der des Servos“ bezeichnet in dieser Tabelle den Wert aus dem
Sitzungsbackup, also aus dem ersten Auslesen nach VERBINDEN. Schreibvorgänge
innerhalb der Sitzung ändern diesen Vergleichswert nicht. Auch ein in zwei
Schritten erhöhter Wert wird mit dem ursprünglichen Wert verglichen. Fehlt
das Backup oder gehört es zu einem anderen Servo, gilt der zuletzt
ausgelesene Wert. Die Warnungen [beim Zurückspielen](#zurückspielen)
vergleichen ebenfalls mit den zuletzt ausgelesenen Werten.

### GESPERRT

![Der Reiter GESPERRT](img/de/servo-kst-locked.png)

Der Reiter erscheint nur bei [KST EXPERT MODE](#expertenmodus) EIN.

| Zeile | Feld |
| --- | --- |
| 20K SEL | 20k_sel, EIN oder AUS: eine Einstellung der Ansteuerung, nicht [der Servotyp](#der-servotyp) |
| LOCK | Lock |
| MODE | Servo oder Gyro Servo |
| PROT1 EN, PROT1 CANCLE, PROT1 TIME, PROT1 PWM, POT ERR, POT SAMPLES, PWM ERR | der Schutzblock, den das Hersteller-Tool verbirgt; `PROT1 CANCLE` ist die Schreibweise des Herstellers |

Diese Werte werden angezeigt und lassen sich nicht ändern. Ihre Funktion
oder ihre Kodierung ist nicht bestätigt. Der Reiter zeigt außerdem den
Pairing-Wert, Register 1D, und die Kartennummer, die das Hersteller-Tool
für dieses Servo braucht. Ein Servo im Modus Gyro Servo lässt sich auslesen, aber
nicht beschreiben: die Limits dieses Modus sind nicht bekannt.

## Expertenmodus

KST EXPERT MODE legt fest, welche Einstellungen und Aktionen der
Programmierer zeigt. Er ist die Zeile, die OPTIONEN auf der Seite KST öffnet, gespeichert mit PRÜFLING,
standardmäßig AUS, und das Panel behält ihn über einen Neustart. Von AUS
auf EIN schaltest du mit 2s Halten der Zeile; ein kürzerer Druck zeigt
`Halte 2s, um KST EXPERT MODE einzuschalten.` auf dem Alarmband und ändert
nichts. Ein Tipp schaltet ihn AUS. EIN hat einen roten Rand und das Warnzeichen.

![KST EXPERT MODE EIN, auf der Optionsseite von KST](img/de/servo-dut-expert.png)

Bei AUS sind diese Punkte verborgen. Der Grund ist die Warnung, die die
[weichen Limits](#ein-wert-der-einen-zweiten-blick-braucht) geben, oder
was nicht bekannt ist:

| Punkt | Wo | Warum er hinter dem Modus liegt |
| --- | --- | --- |
| DEAD BAND | ABSTIMMEN | `Ein kleiner DEAD BAND-Wert kann Pendeln und Erwärmung verursachen.` und unter 1,0µs `Sehr kleiner DEAD BAND-Wert. Pendeln und Erwärmung sind wahrscheinlich.` |
| BOOST | ABSTIMMEN | `Ein höherer BOOST-Wert kann Brummen und Erwärmung verursachen.` |
| STRETCH | ABSTIMMEN | `Ein höherer STRETCH-Wert kann das Servo zum Schwingen bringen.`; bei DEAD BAND unter 1,0µs `Ein kleiner DEAD BAND-Wert und mehr Gain können Schwingungen verursachen.` |
| PAIRING LÖSEN | WEITERES | was das Servo mit Register 1D auf 00 tut, ist nicht bekannt |
| der Reiter GESPERRT | die Reiterleiste | Funktion oder Kodierung seiner Werte sind nicht bestätigt; der Reiter ist in beiden Modi nur zum Lesen |

Jede andere Zeile und Aktion ist in beiden Modi gleich: SOFT START, MAX.
DUTY, TEMPOGRENZE, TEMPO, die Reiter PULS und FAILSAFE, PRÜFEN,
ÄNDERUNGEN VERWERFEN, SCHREIBEN, ZURÜCKSPIELEN, die
Servodateien, der [Endlagenlauf](#der-endlagenlauf) und RUDER > AUTO.

Die Seiten rücken zusammen. ABSTIMMEN zeigt MAX. DUTY und SOFT START in der
ersten Zeile, TEMPOGRENZE und TEMPO in der zweiten. Die Reiterleiste hält 4
Reiter über der Zeile, die bei EIN 5 einnehmen. WEITERES listet PRÜFEN und
ÄNDERUNGEN VERWERFEN. Ein Druck auf die Stelle, an der bei EIN eine
verborgene Zeile stand, erreicht keine verborgene Zeile.

![ABSTIMMEN bei KST EXPERT MODE AUS](img/de/servo-kst-tune-expert-off.png)
![WEITERES bei KST EXPERT MODE AUS](img/de/servo-kst-more-expert-off.png)

Ein verborgener Wert erreicht das Servo trotzdem, wo eine Datei oder ein
Backup ihn hält:

- Das Laden einer Datei übernimmt die ganze Datei in den Entwurf, die
  verborgenen Werte eingeschlossen, und **n WERTE SCHREIBEN** zählt sie.
  Sein 2s-Halten schreibt sie mit den anderen; keine Seite listet sie vor
  dem Schreiben.
- DIESE DATEI PRÜFEN und [PROGRAMMIERMODUS VERLASSEN](#verlassen) mit
  ungeschriebenen Änderungen nennen jeden verborgenen Wert, den der Entwurf
  ändert, zuerst und in der Warnfarbe:
  `DEAD BAND (KST EXPERT MODE): 2.0 -> 1.6us`. Diese Zeilen gehen nie in
  `und n weitere` auf; die Zahl gilt den Werten, die ein Reiter zeigt.
- Die Seite [des Zurückspielens](#zurückspielen) nennt jeden verborgenen
  Wert, den das Zurückspielen ändert, den Pairing-Wert als
  `Pairing (KST EXPERT MODE): 00 -> 5A`. Das Zurückspielen des
  Sitzungsbackups auf ein Servo, dessen Werte das Panel nicht kennt, sagt
  `Auch zurückgespielt (KST EXPERT MODE): DEAD BAND, BOOST, STRETCH, GESPERRT, Pairing.`

![PROGRAMMIERMODUS VERLASSEN nennt die verborgenen Werte](img/de/servo-kst-leave-expert-off.png)

Ein Entwurf, der beim Ausschalten des Modus eine Änderung eines
verborgenen Werts hält, behält sie: **n WERTE SCHREIBEN** zählt sie,
PROGRAMMIERMODUS VERLASSEN nennt sie, und **ÄNDERUNGEN VERWERFEN** verwirft sie. Ein
Wechsel des Modus schließt die Tastatur, die Liste oder die Seite, die im
Programmierer offen ist; eine so geschlossene Seite sendet nichts.

Die anderen Bilder dieser Seite zeigen den Modus EIN.

## Die Schreibfreigabe

Das Panel hält eine Schreibfreigabe, und der IOmcu prüft ihren Schlüssel
bei jedem Schreiben. Standardmäßig ist sie zu. Ein 2s-Halten, das ein
Schreiben, ein Zurückspielen oder ein Lösen des Pairings sendet, öffnet sie
für genau diesen Vorgang; das Ende des Vorgangs schließt sie wieder. Einen
Schalter dafür gibt es nicht: das Halten ist die Zustimmung.

Die Freigabe schließt:

- bei jedem Aufruf des SERVO-Bildschirms,
- wenn der Link zum IOmcu wegfällt oder der IOmcu neu startet,
- bei **STOP** und bei jedem Stopp, den der Prüfstand hält,
- mit jedem **VERBINDEN** und jedem **VERLASSEN**,
- wenn ein Lesen ein anderes Abbild findet als das gehaltene,
- wenn ein Lesen nicht zum Fingerprint passt,
- wenn ein Schreiben, ein Zurückspielen, ein Lesen oder **PRÜFEN** mit
  einem unklaren Servo endet: das Lesen danach öffnet sie nicht wieder,
- wenn ein Lesen ein Servo findet, das zum Vermerk eines unterbrochenen
  Schreibens passt.

Bei geschlossener Freigabe sendet das Panel kein Schreiben, kein
Zurückspielen und kein Lösen des Pairings, und der IOmcu lehnt eines
ab, das ohne den Schlüssel der Freigabe ankommt. Lesen, **PRÜFEN**, das
Speichern in eine Datei und das Laden einer Datei öffnen keine Freigabe.

Die Freigabe öffnet sich mit einem gelesenen Servo. Wo nicht, startet ein Druck
auf **n WERTE SCHREIBEN** kein Halten, und der Reiter nennt den Grund sofort:
ohne gelesenes Servo, mit einem Servo, das nicht zum Fingerprint passt, solange
ein Vorgang läuft, nach einem **STOP**, bei SERVO oder MOTOR EIN und solange das
Panel fragt, ob das Servo das eines unterbrochenen Schreibens ist. Eine Sitzung,
die der IOmcu nach einem unterbrochenen Schreiben gesperrt hat, öffnet sie auch
ohne gelesenes Servo, sobald das Panel das Backup der Sitzung hält: das ist der
Zustand eines Panels, das unter einer solchen Sitzung startet. Die Freigabe
öffnet dann ein Schreiben, das Zurückspielen des Backups der Sitzung. Ein
Ändern, ein Schreiben von Werten, ein Lösen des Pairings und das Laden einer
Datei bleiben abgelehnt bis zu einem Lesen und dem Ende der Sperre. **ALLES
AUSLESEN** liest in diesem Zustand das Servo und zeigt seine Werte; die Sperre
bleibt, und kein Wert wird geändert.

## Schreiben

**n WERTE SCHREIBEN** zählt die Felder, in denen der Entwurf vom Servo
abweicht; bei einem solchen Feld heißt die Taste **1 WERT SCHREIBEN**. Sie
ist aus, wenn nichts geändert ist. Sie steht auf dem Reiter SERVO und in
der Fußzeile unter jedem Reiter; beide arbeiten gleich.

![Drei geänderte Werte](img/de/servo-kst-changes.png)

2s Halten auf **n WERTE SCHREIBEN** startet das Schreiben. Die Taste geht
während des Haltens von Grün nach Bernstein über. Ein Finger, der vor 2s
loslässt oder von der Taste rutscht, sendet nichts. Ein Tipp sendet nichts
und zeigt `Halte 2s, um zu schreiben.` Ein Druck, den die Sitzung ablehnt,
startet kein Halten, und der Reiter nennt den Grund sofort, zum Beispiel
`SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.`
Keine Seite listet die Werte vor dem Schreiben: jeder geänderte Wert ist
auf seinem Reiter markiert, und [VERLASSEN](#verlassen) listet sie.

![Das Halten zum Schreiben nach 1s](img/de/servo-kst-write.png)

1. Das erste Schreiben einer Sitzung speichert die Werte des Servos in
   [eine neue Datei auf der Karte](#das-backup-vor-dem-ersten-schreiben).
   Eine eingehängte Karte, die die Datei nicht annimmt, beendet das
   Schreiben. Ohne eingehängte Karte sagt der Reiter SERVO
   `Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.`, solange
   Änderungen warten, und das Schreiben läuft ohne Datei. Beim Drücken
   fragt das Panel eine eingehängte Karte, ob sie antwortet, mit einem
   Kommando SEND_STATUS (CMD13), und sendet ohne eingehängte Karte nichts;
   findet es keine, prüft es den Steckplatz einmal im nächsten Frame, wo
   eine eingesteckte Karte eingehängt wird. Eine beim Drücken gefundene
   Karte wird noch einmal gefragt, wenn das Halten nach 2s vollständig ist:
   Fehlt sie dann, hält sie das Schreiben auf, und das Band sagt
   `Karte entnommen. Halte erneut, um ohne Backup zu schreiben.` Solange der
   Vermerk eines unterbrochenen Schreibens gehalten wird, wird keine Datei
   gespeichert: das Servo kann halb geschrieben sein, und der Vermerk hält
   seine Werte, wie sie vorgefunden wurden.
2. Das Panel vermerkt das Abbild, das das Servo hält, das Abbild, das das
   Schreiben hinterlassen soll, und den Port: mit Karte in
   `BENCH/KST/CONF/KST.TXT`, ohne im RAM (Arbeitsspeicher). Mit einer Karte,
   die binnen 3s keine Datei annimmt, wird das Schreiben nicht gesendet:
   `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Prüfe die Karte.`
3. Das Panel sendet das Zielabbild. Der IOmcu prüft es gegen dieselben
   Limits, plant die Registerschreibvorgänge und führt sie aus.
4. Jedes geschriebene Register wird zurückgelesen. Wird ein Wert nicht
   übernommen, versucht der IOmcu, den vorherigen Wert wiederherzustellen.
5. `3 Werte geschrieben und geprüft.` oder `1 Wert geschrieben und geprüft.`
   beendet es und löscht den Vermerk.

Die Schreibvoraussetzungen werden nach dem Speichern der Servodatei und noch
einmal nach dem Speichern des Vermerks geprüft, bevor ein Frame zum Servo
gesendet wird: Der richtige Port muss im Programmiermodus sein, ohne laufenden
Vorgang; STOP darf nicht gesetzt sein, SERVO und MOTOR nicht EIN, und die
Schreibfreigabe muss offen sein. Ein Aufruf des SERVO-Bildschirms, während die
Karte schreibt, schließt die Freigabe. Eine Ablehnung beendet das Schreiben,
ohne etwas zu senden, löscht seinen Vermerk, auch auf der Karte, und lässt die
geänderten Werte stehen. Die Zeile nennt die Ablehnung:

| Bei der Antwort der Karte | Zeile |
| --- | --- |
| die Freigabe ist zu | `Schreiben vor dem Senden gesperrt. Halte die Taste erneut 2s.` |
| der Port meldet PWM, oder ein anderer Port ist belegt | `Kein Servo verbunden. Tippe zuerst auf VERBINDEN.` |
| der Port meldet einen laufenden Vorgang, oder sein Status ist noch nicht gelesen | `Ein anderer Schritt läuft noch: Warte, bis er endet.` |
| SERVO oder MOTOR ist EIN | `SERVO oder MOTOR ist EIN. Schalte zuerst aus, dann kann der Port übernommen werden.` |

Ein **STOP** beendet das Schreiben sofort, wie unter [Stopps und
Ausfälle](#stopps-und-ausfälle). Der Prüfstand nimmt kein Einschalten an,
solange der Port belegt ist; die Prüfung fängt dennoch einen vom IOmcu als
eingeschaltet gemeldeten Zustand ab. Eine Karte, die nicht antwortet, beendet
das Schreiben: nach 5s bei der Datei des Servos, nach 3s beim Vermerk.

Ein geschriebener und zurückgelesener Wert steht im Servo; er wirkt ab
dem nächsten Einschalten des Servos
([der Versorgungszyklus](#der-versorgungszyklus)). Ein Schreiben schaltet
die Versorgung nicht: sein Prüfen ist das Rücklesen derselben Sitzung, im
Programmiermodus. **VERLASSEN** nach dem Schreiben schaltet die Versorgung
mit PD mini aus und ein, und die Meldung nach dem Schreiben sagt es.

Nur Register, deren Wert sich ändert, werden geschrieben. Register 00 wird
nie geschrieben; Register 1D schreibt nur **PAIRING LÖSEN**.

![Ein Schreiben ist fertig](img/de/servo-kst-written.png)

| Meldung | Das Servo |
| --- | --- |
| `Für diese Werte gibt es keine sichere Reihenfolge: Schreibe weniger auf einmal.` | hält, was es hielt; nichts wurde gesendet |
| `Zu viele Änderungen auf einmal, nichts geschrieben: Ändere weniger, dann schreibe neu.` `Teile die Änderungen auf. Schreibe weniger Werte auf einmal.` | hält, was es hielt; nichts wurde gesendet. Der Planer hört nach 216.000 Arbeitseinheiten ohne Ergebnis auf. Die Sitzung läuft weiter, und die offenen Werte bleiben |
| `Schreiben gescheitert, das Servo behält die alten Werte: Prüfe den Stecker, schreibe neu.` | hält, was es hielt |
| `Schreiben gescheitert, der alte Wert steht wieder: Prüfe den Stecker, schreibe neu.` | hält, was es hielt |
| `Schreiben fehlgeschlagen. Zuvor geschriebene Werte bleiben. Tippe auf ALLES AUSLESEN.` | hält die Register, die vor dem fehlgeschlagenen geschrieben wurden, und in den übrigen den alten Wert. Die zweite Zeile nennt das Register und die Zahl der erledigten Schreibvorgänge. **ALLES AUSLESEN** kommt vor dem nächsten Schreiben |
| `Schreiben fehlgeschlagen. Der Vorgang ließ sich nicht rückgängig machen.` | ist unklar: [zurückspielen](#ein-unterbrochenes-schreiben) |
| `Ein Register hat sich ohne Schreibzugriff geändert.` | ist unklar |
| `Das Servo enthält nicht die geschriebenen Werte: Lies es erneut aus, dann schreibe neu.` | ist unklar |

Eine Meldung über ein fehlgeschlagenes Schreiben nennt das Register und die
Zahl der erfolgten Schreibvorgänge: `Register 03. 1 Schreibvorgang abgeschlossen.`

## Backups

| Backup | Speicherort | Bleibt erhalten bis |
| --- | --- | --- |
| Der Sitzung | dem IOmcu: das erste nach **VERBINDEN** gelesene Abbild | **VERLASSEN**, ein Aus- und Einschalten des Servos, ein Neustart des IOmcu |
| Die Datei der Sitzung | der Karte: die 32 Register des Servos, wie sie vor dem ersten Schreiben der Sitzung stehen. Keine, solange keine Karte eingehängt ist | die Datei wird von der Karte entfernt |
| Vor einem Schreiben | dem Panel, in `BENCH/KST/CONF/KST.TXT` oder im RAM | das Schreiben endet geprüft, oder der Vermerk wird verworfen |

`KST.TXT` ist der Vermerk eines laufenden Schreibens: Text von höchstens
400 Bytes im Ordner `BENCH/KST/CONF` der Karte mit der Zeile `RCBENCH KST 2`, den
Zeilen `journal=`, `target=`, `port=` und `pin=` und `check=` mit der
CRC-16 (zyklische Redundanzprüfung) der Bytes davor. `pin=` hält den GPIO
(General-Purpose Input/Output), den der Port beim Schreiben trieb, in zwei
Hexadezimalziffern: `0D` für GPIO 13, `FF`, wenn das Panel für den Port keinen
Pin kannte. Ein Vermerk der Version 1 (`RCBENCH KST 1`, keine Zeile
`pin=`) wird gelesen und nennt nur den Port. Ein Pin über GPIO 47 wird ebenso
gelesen: der Vermerk bleibt, und seine Zeilen nennen den Port. Ein Schreiben am Port eines
Servo Moduls ergibt einen Vermerk der Version 3, `RCBENCH KST 3`, mit der Zeile `node=` nach
`pin=`: 1 bis 9 für S1 bis S9, und der Zeile `addr=` mit der Bluetooth-Adresse des Moduls. `port=`
und `pin=` sind dann die des Moduls. Der Vermerk gilt nur für dieses Modul, einer ohne `addr=` für
diesen Port jedes Servo Moduls. Ein Vermerk der
Version 2 oder 1 sagt nicht, wessen Port er meint: Er gilt für den Port des Prüfstands mit dieser
Nummer und für den Port des Servo Moduls, der den GPIO in `pin=` treibt. Eine Datei, deren Prüfsumme
nicht stimmt, wird nicht benutzt:
`KST.TXT auf der Karte ist nicht lesbar, das Panel übergeht sie. Lösche sie am Computer.` Der Name `KST`
gehört dem Vermerk: keine Servodatei bekommt ihn, und die Liste der Dateien
lässt ihn aus.

Das Panel schreibt den Text zuerst nach `KST.NEW` und benennt die
vollständige Datei dann in `KST.TXT` um. Unterbricht ein Kartenfehler oder
Stromausfall das Schreiben, bleibt `KST.TXT` unverändert oder eine
vollständige `KST.NEW` bleibt erhalten. Beim Einschalten verwendet das
Panel `KST.NEW`, wenn ihre Prüfsumme stimmt, und benennt sie um. Andernfalls
entfernt es `KST.NEW` und verwendet `KST.TXT`. Ein fehlgeschlagener
Schreibvorgang auf die Karte wird alle 5s wiederholt, bis er gelingt.
Das gilt auch für das Entfernen eines auf dem Panel verworfenen Vermerks.

## Servodateien

Eine Servodatei ist eine Textdatei im Ordner `BENCH/KST/CONF` der SD-Karte
des Panels mit den 32 Registern eines Servos, benannt `<name>.TXT`. Das Panel
legt den Ordner mit dem ersten Speichern an, jede fehlende Ebene davon:
`BENCH`, `BENCH/KST`, dann `BENCH/KST/CONF`. Firmware 0.21.0 und älter speichert
Dateien und Vermerk in `KST`. Das Panel liest diesen Ordner nicht.
Verschiebe seine Dateien am Computer nach `BENCH/KST/CONF`. **DATEIEN**
öffnet die Liste. Die Zeile ist im Programmiermodus verfügbar, wenn das
Servo erfolgreich ausgelesen wurde und sein Zustand nicht unklar ist.
Andernfalls erscheint beim Tippen `Lies zuerst das Servo aus. Tippe auf ALLES AUSLESEN.`
Speichern und Laden öffnen keine Schreibfreigabe. Das Laden einer Datei ändert nur den Entwurf auf dem Panel;
die Werte im Servo bleiben unverändert.

![Die Dateien auf der Karte](img/de/servo-kst-files.png)

Der erste Eintrag speichert die Einstellungen. Darunter stehen die
Dateien nach Namen sortiert, 5 je Seite, jeweils mit ihrem Servotyp.
Bei einer Datei ohne Typzeile wird kein Typ angezeigt. Die Dateien mit einem vorgeschlagenen Namen, `KST` und
3 Ziffern, stehen zusammen an der Stelle von `KST000`, die höchste Nummer
zuerst. Über die Liste ist jede Servodatei auf der Karte erreichbar. Bei mehr als
5 Dateien zählt der Titel sie, `DATEIEN 1 BIS 5 VON 7`, und
`Zeige weitere Dateien an.` blättert, nach der letzten Seite zurück zur
ersten. Das Panel fragt die Karte für jede Seite und wartet höchstens 5s
darauf.

![Die erste Seite von 7 Dateien](img/de/servo-kst-files-next.png)
![5 Dateien, zwei je Zeile](img/de/servo-kst-files-five.png)
![Eine Karte ohne Servodateien](img/de/servo-kst-files-none.png)

### Der Servotyp

Ein Servo und eine Datei sind V6 oder V8. Kein Register hält die Serie:
der Hersteller gibt 20k_sel, Register 04 Bit 6, ab Werk als gesetzt für V6
(Ansteuerung mit 20kHz) und gelöscht für V8 (Ansteuerung mit 333Hz) an,
und das Bit ist eine Einstellung der Ansteuerung. Am Prüfstand wurde bei V8-Flächenservos ein gesetztes 20k_sel ausgelesen;
bei einem V8-Servo, das kein Flächenservo ist, war es gelöscht. Die Modelle
wurden nicht aufgezeichnet. Wähle den Typ deshalb selbst:

- Sobald das Servo ausgelesen ist, zeigt **TYP** den Typ, den 20k_sel nahelegt,
  mit Fragezeichen, `V6?` oder `V8?`, und die Zeile unter dem Zustand lautet
  in der Warnfarbe
  `Typ nicht gewählt. 20k_sel deutet auf V6 hin. Prüfe das Etikett und stelle TYP ein.`
- Ein Tippen auf **TYP** öffnet `SERVOTYP LAUT ETIKETT DES SERVOS` mit
  **V6** und **V8**. Der gewählte Typ erscheint ohne Fragezeichen, und die Zeile lautet
  `Servotyp V6, unter TYP gewählt.`
- Der Typ gehört der Sitzung: **VERLASSEN**, eine verlorene Sitzung und ein
  Neustart des IOmcu löschen ihn. Ein zweites **ALLES AUSLESEN** behält
  ihn. Er wird nie ins Servo geschrieben; 20k_sel bleibt wie gelesen, auf
  dem Reiter GESPERRT als **20K SEL**.
- Ein Speichern schreibt den gesetzten Typ in die Typzeile der Datei; ohne
  gesetzten Typ hat die Datei keine Typzeile.
- Ein Laden vergleicht die Typzeile der Datei mit dem gesetzten Typ. Ein
  Tippen auf eine Datei ohne gesetzten Typ öffnet zuerst
  `SERVOTYP VOR DEM LADEN WÄHLEN`; die Wahl setzt den Typ, und das Laden folgt,
  **ABBRECHEN** lädt nichts.

![Die Liste TYP](img/de/servo-kst-type.png)
![Ein gesetzter Typ](img/de/servo-kst-type-set.png)
![Der Typ vor einem Laden](img/de/servo-kst-type-first.png)
![Ein V8-Servo und eine V6-Datei](img/de/servo-kst-file-v6.png)

Eine Datei im Format 1, geschrieben von Firmware 0.23.0 und älter, nennt
den aus 20k_sel abgeleiteten Typ. Diese Zeile enthält keine vom Bediener
bestätigte Typangabe. Die Liste zeigt deshalb keinen Typ, und die Datei
lässt sich unabhängig vom gewählten Servotyp laden. Ihre Typzeile muss
jedoch zu ihrem eigenen 20k_sel passen, sonst wird sie abgelehnt. Eine
bearbeitete Datei im Format 1 wird wie eine bearbeitete Datei ohne
Typzeile geladen.

### Speichern

`Speichere die Servowerte in einer neuen Datei.` öffnet die Texttastatur mit
dem nächsten freien Vorgabenamen, `KST001` bis `KST999`. Die Tastatur
nimmt bis zu 16 Zeichen: A bis Z, 0 bis 9, `-`, `_` und den Punkt. **OK** speichert. Die Kartenverwaltung prüft den Namen und ersetzt keine
vorhandene Datei. Beim Namensvergleich wird Groß- und Kleinschreibung
nicht unterschieden. Eine
Datei mit einem längeren Namen, bis zu 32 Zeichen, wird gelistet und
geladen; eine Zeile, die sie nennt, zeigt ihren Anfang, `..` und ihr Ende, 16 Zeichen.

![Der Name einer neuen Datei](img/de/servo-kst-name.png)

| Ergebnis | Gezeigt |
| --- | --- |
| Gespeichert | `Servowerte auf der Karte gespeichert: WING-R.` |
| Ein Punkt am Anfang oder am Ende, oder ein reservierter Name: `KST`, `CON`, `PRN`, `AUX`, `NUL`, `COM1` bis `COM9`, `LPT1` bis `LPT9`, allein oder vor einem Punkt | die Tastatur bleibt offen unter `UNGÜLTIGER NAME`; `Dieser Name ist reserviert oder beginnt oder endet mit einem Punkt: Gib einen anderen ein.` |
| Eine Datei hat den Namen | die Tastatur bleibt offen unter `NAME VERGEBEN. WÄHLE EINEN ANDEREN.`; `Eine Datei hat diesen Namen schon und bleibt: Gib einen anderen ein.` |
| Keine Karte | `Keine Karte, nichts ins Servo geschrieben. Lege eine Karte ein.` |
| Karte voll, oder `KST001` bis `KST999` sind beim Backup vor einem Schreiben alle vergeben | `Die Karte ist voll, nichts ins Servo geschrieben. Lösche Dateien.` |
| Die Karte ist schreibgeschützt, oder `BENCH`, `BENCH/KST` oder `BENCH/KST/CONF` auf der Karte ist eine Datei und kein Ordner | `Nicht gespeichert: Nimm den Schreibschutz weg. Hilft das nicht, prüfe BENCH/KST/CONF am Computer.` |
| Die Karte bricht das Schreiben der Datei ab oder antwortet nicht binnen 5s | `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Lege sie neu ein.` |

![Ein vergebener Name](img/de/servo-kst-name-exists.png)
![Ein nicht erlaubter Name](img/de/servo-kst-name-bad.png)
![Eine gespeicherte Datei](img/de/servo-kst-name-saved.png)
![Keine Karte](img/de/servo-kst-card-none.png)
![Eine volle Karte](img/de/servo-kst-card-full.png)

Ein Speichervorgang, der erst nach dem Zeitlimit von 5s endet, legt
trotzdem eine Datei an. Läuft kein anderer Dateivorgang, wechselt die
Meldung zu `Servowerte auf der Karte gespeichert:` mit dem Dateinamen.
Die Datei zählt als Backup der Sitzung, wenn das Servo noch die
gespeicherten Werte enthält und danach nichts geschrieben wurde.

Gespeichert wird das ausgelesene Abbild einschließlich der gesperrten
Felder. Das gilt auch für ein Servo, das nicht zum Fingerprint passt.

### Das Backup vor dem ersten Schreiben

Das erste Schreiben, Zurückspielen oder Lösen des Pairings einer Sitzung
speichert das Abbild des Servos ohne Nachfrage in eine neue Datei unter dem
nächsten freien Vorgabenamen. Die Seite eines Zurückspielens oder eines
Lösens des Pairings sagt
`Die bisherigen Servowerte werden vor dem Schreiben in einer neuen Kartendatei gesichert.` Das Servo empfängt
nichts, bevor die Karte die Datei hält. Eine eingehängte Karte, die voll
ist, beim Schreiben einen Fehler meldet oder zwischen Anfrage und Datei
entnommen wird, beendet das Schreiben mit den Zeilen der Tabelle oben, und
nichts wird auf das Servo geschrieben. Schaffe Platz auf der Karte oder entnimm sie und schreibe ohne
Backup-Datei, bevor du es erneut versuchst. Der Reiter SERVO nennt die
Datei danach: `Backup-Datei dieser Sitzung: KST003.` Ein Speichern von Hand
vor dem ersten Schreiben der Sitzung zählt als diese Datei. Ein Speichern
von Hand nach einem Schreiben enthält die geschriebenen Werte und lässt die
Zeile unverändert. Ein Lesen, das andere Werte findet, lässt das nächste
Schreiben erneut speichern.

Ein Servo mit unklarem Zustand ist die Ausnahme: Sein Abbild eignet sich
nicht als verlässliches Backup. Das Backup der Sitzung lässt sich deshalb
zurückspielen, ohne vorher eine Datei zu speichern.

#### Ohne Karte

Ohne eingehängte Karte sind das Schreiben, das Zurückspielen und das Lösen
des Pairings nicht gesperrt. Solange Änderungen warten, zeigt der Reiter
SERVO `Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.` in der
Warnfarbe, und 2s Halten auf **n WERTE SCHREIBEN** sendet das Schreiben
ohne Datei. Die Seite, deren Halten ein Zurückspielen oder ein Lösen des
Pairings sendet, trägt drei weitere Zeilen:

```
Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.
Das Backup dieser Sitzung liegt nur im Speicher des Prüfstands. Es geht beim Sitzungsende oder bei Stromausfall am Prüfstand verloren.
```

Halte auf dieser Seite 2s lang gedrückt, um auch diese Hinweise zu
bestätigen. Ein zweites Halten ist nicht nötig. Lässt du vor Ablauf der
2s los, wird nichts gesendet.

![Geänderte Werte ohne Karte](img/de/servo-kst-write-nocard.png)

Nach einem solchen Schreiben zeigt der Reiter SERVO
`Keine Karte, keine Backup-Datei: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege eine Karte ein.` anstelle des
Dateinamens. Die einzige Kopie des Servos, wie es vorgefunden wurde, ist
das Backup der Sitzung im IOmcu: **VERLASSEN**, ein Neustart des
IOmcu und ein Stromausfall des Prüfstands beenden es, und die Werte,
die das Servo vor dem Schreiben hielt, sind dann aus dem Prüfstand nicht
wiederherstellbar.

![Der Reiter SERVO nach einem Schreiben ohne Karte](img/de/servo-kst-nofile.png)

| Fall | Ergebnis |
| --- | --- |
| Eine Karte wird später in der Sitzung eingehängt | das nächste Schreiben, Zurückspielen oder Lösen des Pairings speichert zuerst die Backup-Datei. Die Datei hält das Backup der Sitzung, das vor dem ersten Schreiben gelesene Abbild. Die Zeile im Reiter SERVO wechselt zum Dateinamen |
| Der Link fällt weg und kommt wieder, oder das Panel startet, unter einer Sitzung, die der IOmcu hält | die Schreiben der Sitzung sind dem Panel nicht bekannt. Das nächste Schreiben, Zurückspielen oder Lösen des Pairings speichert zuerst die Backup-Datei, und die Datei hält das Backup der Sitzung, nicht das Servo, wie es zuletzt gelesen wurde. Ein Speichern über **DATEIEN** zählt nur als Backup-Datei, solange das Servo dem Backup der Sitzung gleicht |
| Das Servo kann geschriebene Werte halten, und das Panel hält das Backup der Sitzung nicht | das Schreiben geht ohne Datei, und der Reiter SERVO und die Seite eines Zurückspielens oder Lösens tragen die Zeilen oben: das Servo, wie es zuletzt gelesen wurde, wird nicht als Backup-Datei gespeichert |
| Der IOmcu startet neu | seine Sitzung und das Backup der Sitzung sind weg. **VERBINDEN** beginnt eine Sitzung, und ihr erstes Schreiben speichert das Servo, wie diese Sitzung es vorfindet |
| Ein Speichern über **DATEIEN** nach einem Schreiben ohne Karte | speichert das Servo, wie es steht; es zählt nicht als Backup-Datei |
| Die Karte wird entnommen, während eine Seite des Zurückspielens oder Lösens offen ist, die die Datei zusagt | das Halten sendet nichts, und die Seite kommt mit den drei Zeilen zurück; ihr eigenes Halten von 2s sendet den Vorgang |
| Die Karte wird während des 2s-Haltens auf **n WERTE SCHREIBEN** entnommen, im Reiter oder in der Fußzeile | nichts wird geschrieben, die Änderungen bleiben; das Band sagt `Karte entnommen. Halte erneut, um ohne Backup zu schreiben.` Das nächste 2s-Halten, beim Drücken ohne Karte, schreibt ohne Datei |
| Keine Karte beim Drücken von **n WERTE SCHREIBEN** | der Reiter SERVO sagt `Keine Karte, also keine Backup-Datei. Lege für ein Backup eine Karte ein.`, und das 2s-Halten schreibt ohne Datei |
| Die Karte wird entnommen, nachdem die Backup-Datei gespeichert ist | spätere Schreiben der Sitzung werden gesendet; der Vermerk des Schreibens bleibt im RAM |
| **DATEIEN**, Speichern und Laden ohne Karte | abgelehnt: `Keine Karte, nichts ins Servo geschrieben. Lege eine Karte ein.` |
| Eine Karte, die nach dem Start des Panels eingesteckt, entnommen oder getauscht wird | das Panel sieht in den Steckplatz, wenn der Programmierer öffnet, bei jedem **VERBINDEN** und bei jedem Tippen auf **ALLES AUSLESEN**, **DATEIEN**, **ZURÜCKSPIELEN**, **WEITERES** und bei jedem Druck auf **n WERTE SCHREIBEN**: Eine eingesteckte oder getauschte Karte wird eingebunden, eine entnommene freigegeben. Der Blick auf eine eingebundene Karte ist ein Befehl SEND_STATUS (CMD13). Eine Dateianfrage (Liste, Laden, Speichern) läuft auf der Karte, für die sie gestellt wurde; ist bis dahin eine andere an ihrer Stelle eingebunden, findet sie keine Karte. Der Vermerk eines Schreibvorgangs geht auf die Karte, deren Vermerk der Programmierer zuletzt gelesen hat, nie auf eine an ihrer Stelle eingebundene, bevor der nächste Blick deren Vermerk liest. Das Tippen, das eine neue Karte findet, liest noch den Kartenzustand von vorher; das nächste hat ihn, und eine offene Seite des Zurückspielens oder Lösens wechselt zur Seite mit der Datei |

Eine Karte, die sich nicht einbinden lässt, gilt als nicht vorhanden.
Schreiben, Zurückspielen und Lösen des Pairings folgen dem oben
beschriebenen Ablauf ohne Karte; **DATEIEN** ist nicht verfügbar.
Die Meldungen nennen statt `Keine Karte: Lege eine ein` den erkannten Zustand
([Das Format der SD-Karte](Screens-bench-de.md#das-format-der-sd-karte)):

| Wo | Karte ist weder FAT32 noch exFAT (FAT: File Allocation Table; exFAT: extended FAT): NTFS (New Technology File System), eine GPT (GUID-Partitionstabelle) oder nicht formatiert | Karte nicht lesbar |
| --- | --- | --- |
| Der Reiter SERVO mit Änderungen und die Seite eines Zurückspielens oder Lösens | `Karte ohne FAT32 oder exFAT, also keine Backup-Datei. Nimm eine andere Karte.` | `Karte nicht lesbar, also keine Backup-Datei. Lege sie neu ein.` |
| Die Seite eines Zurückspielens oder Lösens, Backup-Datei gespeichert | `Karte ohne FAT32 oder exFAT: Die alten Werte bleiben nur im Panel. Nimm eine andere Karte.` | `Karte nicht lesbar: Die alten Werte bleiben nur im Panel. Lege sie neu ein.` |
| Der Reiter SERVO | `Karte ohne FAT32 oder exFAT: ZURÜCKSPIELEN geht nur in dieser Sitzung. Nimm eine andere Karte.` | `Karte nicht lesbar: ZURÜCKSPIELEN geht nur in dieser Sitzung. Lege sie neu ein.` |
| **DATEIEN** | `Karte ohne FAT32 oder exFAT, nichts ins Servo geschrieben. Nimm eine andere Karte.` | `Karte nicht lesbar, nichts ins Servo geschrieben. Lege sie neu ein.` |

### Laden

Tippe auf eine Datei, um sie zu laden. Ihre änderbaren Felder werden
wie manuelle Eingaben in den Entwurf übernommen. Abweichende Werte sind
markiert; **n WERTE SCHREIBEN** zeigt ihre Anzahl. Erst 2s Halten auf
dieser Taste sendet Werte an das Servo.

![Eine geladene Datei](img/de/servo-kst-file-loaded.png)

| Datei | Gezeigt |
| --- | --- |
| Vom Prüfstand gespeichert, Prüfsumme intakt | `KST001 geladen. 3 Werte weichen von den Servowerten ab.` oder `KST001 geladen. 1 Wert weicht von den Servowerten ab.` |
| Bearbeitet, mit Typzeile und ohne Prüfsummenzeile | dasselbe und `Bearbeitete Datei: 27 von 27 Werten, wie manuelle Eingaben geprüft.` |
| Bearbeitet, ohne Typzeile | dasselbe und `Bearbeitete Datei ohne Servotyp: 27 von 27 Werten, wie manuelle Eingaben geprüft.` |
| Enthält die änderbaren Werte des Servos | `KST001 stimmt mit den Servowerten überein. Nichts zu schreiben.` |
| Von einem anderen Typ als dem unter **TYP** gesetzten | `Die Datei ist für V8, TYP sagt V6: Wähle eine andere Datei oder korrigiere TYP.` |
| Angetippt ohne gesetzten Typ | die Liste `SERVOTYP VOR DEM LADEN WÄHLEN`; das Laden folgt der Wahl. Die eigene Ablehnung des Modells lautet `Wähle zuerst den Servotyp unter TYP: V6 oder V8, wie auf dem Servoetikett angegeben.` |
| Prüfsummenzeile vorhanden und falsch | `Die Datei ist beschädigt oder geändert: Wähle eine andere.` `Ohne Prüfsummenzeile wird sie als bearbeitete Datei geladen.` |
| Keine Servodatei | `Das ist keine Datei mit Servowerten: Wähle eine andere.` |
| Eine Zeile, die sich nicht lesen lässt | `Zeile 12 der Datei ist nicht lesbar: Wähle eine andere Datei.` |
| Von einer späteren Formatversion geschrieben | `Ein neuerer Prüfstand schrieb diese Datei: Aktualisiere das Panel, um sie zu laden.` |
| Ein Wert außerhalb seines harten Limits | `Nicht geladen, Zeile 9: MAX. DUTY liegt außerhalb. Korrigiere sie oder wähle eine andere Datei.` |
| Werte, die zusammen ein hartes Limit verletzen | `Nicht geladen. Korrigiere diesen Wert in der Datei oder wähle eine andere:` und die Zeile des Limits |
| Die Karte lässt sich nicht lesen oder antwortet nicht binnen 5s | `Die Karte lässt sich nicht lesen: Lege sie neu ein.` |
| Keine Servodatei auf der Karte | `Keine Servodateien auf der Karte: Speichere zuerst eine.` |

![Eine Datei des anderen Typs](img/de/servo-kst-file-type.png)
![Eine beschädigte Datei](img/de/servo-kst-file-damaged.png)
![Eine bearbeitete Datei](img/de/servo-kst-file-edited.png)
![Eine bearbeitete Datei ohne Typzeile](img/de/servo-kst-file-untyped.png)
![Eine Datei mit den Werten des Servos](img/de/servo-kst-file-same.png)
![Eine Zeile, die sich nicht lesen lässt](img/de/servo-kst-file-bad.png)
![Eine Datei eines späteren Formats](img/de/servo-kst-file-newer.png)
![Ein Wert außerhalb seines harten Limits](img/de/servo-kst-file-hard.png)

Bei einer bearbeiteten Datei zeigt die Meldung, wie viele der
27 änderbaren Werte die Datei enthält. Fehlende Werte bleiben so,
wie sie aus dem Servo ausgelesen wurden.

Eine Datei, deren Werte ein weiches Limit überschreiten, das die Werte des
Servos einhalten, öffnet DIESE DATEI PRÜFEN, bevor etwas zum Entwurf wird.
Die Seite hat 12 Zeilen: die Zeile der Datei, die Zeile einer bearbeiteten
Datei, die abweichenden Werte, wie [PROGRAMMIERMODUS VERLASSEN](#verlassen) sie
listet, 4 oder 3 und `und 2 weitere`, und dieselben Warnzeilen wie eine
Änderung über diese Limits hinaus; bei mehr Warnungen als Zeilen zählt die
letzte Zeile den Rest. **2s HALTEN ZUM
LADEN** für 2s übernimmt die Werte in den Entwurf. **ABBRECHEN** lässt den
Entwurf, wie er war.

Die weichen Limits vergleichen mit dem Servo, wie die Sitzung es vorfand, nicht
wie zuletzt geschrieben, und die Schreibfreigabe spielt keine Rolle.
Ein Servo, gefunden mit Left Angle 100 und auf 97 geschrieben, nimmt eine Datei
mit 98 ohne Seite: 98 liegt unter dem, was die Sitzung vorfand. Die nächste
Sitzung findet 97, und dieselbe Datei ist eine Erhöhung und öffnet die Seite.
Die Seite sagt nichts über den Prüfwert einer Datei: Eine von Hand bearbeitete
Datei sagt das in ihrer eigenen Zeile, mit oder ohne Seite.

![Die Warnungen einer Datei](img/de/servo-kst-file-soft.png)

### Was eine Datei nicht zurückspielt

Wenn du eine Datei lädst und den Entwurf anschließend schreibst, werden
nur die änderbaren Felder übertragen. Die folgenden Werte bleiben im
Servo unverändert, unabhängig vom Dateiinhalt:

- 20k_sel,
- Lock,
- der Modus, Servo oder Gyro Servo,
- der Schutzblock des Reiters GESPERRT,
- der Pairing-Wert, Register 1D,
- Register 00 und jedes Bit, das zu keinem benannten Feld gehört.

Eine Datei, die dort abweicht, wird geladen, und die Abweichung wird
gezählt: `2 gesperrte Werte weichen ab. Sie werden nicht geschrieben.` oder
`1 gesperrter Wert weicht ab. Er wird nicht geschrieben.` Der Reiter GESPERRT
markiert jeden solchen Wert mit `!`. Eine Datei, deren
20k_sel von dem des Servos abweicht, wird genauso geladen: die Typzeile,
gegen den unter **TYP** gesetzten Typ gehalten, ist die einzige Prüfung
des Typs.

![Gesperrte Werte, die abweichen](img/de/servo-kst-file-locked.png)

Nur durch Zurückspielen des Sitzungsbackups lassen sich gesperrte
Register schreiben. Dieses Backup ist nur bis zum Ende der Sitzung
verfügbar.

## Zurückspielen

**ZURÜCKSPIELEN** öffnet die Liste dessen, was sich zurückspielen lässt.
Jedes Zurückspielen braucht 2s Halten, das [die Schreibfreigabe](#die-schreibfreigabe)
dafür öffnet. Bei
[KST EXPERT MODE](#expertenmodus) AUS nennt seine Seite jeden Wert, den
die Reiter verbergen und den das Zurückspielen ändert.

![Die Liste zum Zurückspielen](img/de/servo-kst-restore-list.png)
![Das Backup der Sitzung zurückspielen](img/de/servo-kst-restore.png)

| Quelle | Zurückgeschrieben | Nicht zurückgespielt |
| --- | --- | --- |
| `Backup der zuerst in dieser Sitzung ausgelesenen Werte.` | jedes abweichende Register, vom IOmcu aus dem Abbild, das er selbst hält; ohne die Limit-Prüfungen, und die Seite sagt es. Ein abweichendes Register, das kein Schreiben der Sitzung geändert hat, beendet das Zurückspielen vor seinem ersten Schreiben | nichts |
| `Werte vor dem unterbrochenen Schreibvorgang.` | die änderbaren Felder, als Schreiben mit jeder Limit-Prüfung | die gesperrten Felder, Register 00 und der Pairing-Wert |
| `Werte vor dem Endlagenlauf.` | nur mit [Label](Servo-de.md#gelabelte-servos-ablage): LEFT ANGLE, RIGHT ANGLE, PULSE LOWER und PULSE UPPER, wie dieses Servo sie vor seinem ersten fehlgeschlagenen [Endlagenlauf](#der-endlagenlauf) hatte, als Schreiben mit jeder Limit-Prüfung | jedes andere Feld |
| `Werte vor einem Fehllauf (4).` | dieselben vier Felder des Eintrags, der in der Liste gewählt wird ([Servo: Die Werte vor einem fehlgeschlagenen Lauf](Servo-de.md#die-werte-vor-einem-fehlgeschlagenen-lauf)) | jedes andere Feld |

Ein Zurückspielen aus dem Abbild des Panels ist ein gewöhnliches
Schreiben: der IOmcu nimmt ein ungeprüftes Zurückspielen nur für das
Backup an, das er selbst hält, und diese Prüfung wird nicht abgeschwächt.
Die Seite zählt die gesperrten Werte, die abweichen und bleiben:
`2 gesperrte Werte weichen ab. Sie bleiben unverändert.` oder
`1 gesperrter Wert weicht ab. Er bleibt unverändert.` Eine Servodatei steht nicht in
dieser Liste: [ein Laden](#laden) macht sie zum Entwurf, und das
gewöhnliche Schreiben sendet ihn.

Ein Backup, dessen Werte ein weiches Limit überschreiten, das die Werte des
Servos einhalten, öffnet zuerst BACKUP PRÜFEN. Die Seite listet die
Warnungen dieser Limits, dieselben Zeilen wie bei einer Änderung über sie
hinaus, höchstens 5; bei mehr als 5 zählt die fünfte Zeile den Rest.
**2s HALTEN ZUM FORTFAHREN** öffnet die Seite des Zurückspielens, die
ein eigenes Drücken und 2s Halten braucht. Das Zurückspielen des Backups
der Sitzung wird genauso geprüft, solange die Werte des Servos bekannt sind.

![Die Warnungen eines Backups](img/de/servo-kst-restore-check.png)

Das Backup der Sitzung gehört zu dem Servo, von dem es gelesen wurde. Weichen
die ausgelesenen Werte in einem Feld vom Backup ab, das kein
Schreibvorgang der Sitzung ändern sollte, behandelt das Panel das Servo
als ein anderes: `Das ist ein anderes Servo. Das Backup dieser Sitzung gehört nicht dazu.` `Tippe auf VERLASSEN, dann VERBINDEN: Die neue Sitzung hat ein eigenes Backup.` Die Schreibfreigabe schließt, die Liste zum Zurückspielen
enthält das Backup der Sitzung nicht, und kein Zurückspielen davon wird
gesendet. **VERLASSEN** und **VERBINDEN** beginnen eine Sitzung, deren
Backup das dieses Servos ist. Eine Lesung des ersten Servos bringt sein
Backup zurück. Ein Schreiben, das die Karte, ein Stopp oder der IOmcu
nicht starten lässt oder das der IOmcu beendet, ohne dass ein Register
geschrieben ist, zählt nicht als Schreiben: seine Felder unterscheiden
die Servos weiterhin. Dasselbe gilt für ein Schreiben, das rückgängig
gemacht und zurückgelesen ist, ohne dass ein Schreiben als erledigt
gezählt ist.

Der IOmcu vergleicht noch einmal, Register für Register, bei der
Lesung vor dem ersten Schreiben eines Zurückspielens des Backups der
Sitzung. Er hält die Menge der Register, die die Schreibvorgänge der
Sitzung geändert haben. Weicht ein Servo in einem anderen Register vom Backup
ab, wird es als ein anderes Servo behandelt: das Zurückspielen endet mit
`Servowerte weichen von den ausgelesenen Werten ab. Tippe auf ALLES AUSLESEN.`, kein Register wird
geschrieben, die Schreibfreigabe schließt, und der Port nimmt nur
**ALLES AUSLESEN** an, bis das Servo gelesen ist. Das Zurückspielen repariert
deshalb kein Register, das etwas anderes als ein Schreiben der Sitzung
geändert hat. Nach einem Schreiben, das ohne vollständige Lesung des Servos
endete, zählen die Register, die bei der nächsten vollständigen Lesung
abweichen, als von diesem Schreiben geändert.

Solange nach einem Schreibvorgang mit unklarem Ergebnis ein erneutes
Auslesen nötig ist und die Sitzung nicht gesperrt ist, enthält die Liste
zum Zurückspielen kein Sitzungsbackup: `Lies zuerst das Servo aus. Tippe auf ALLES AUSLESEN.`

Ein Zurückspielen, ein Lösen des Pairings oder ein Schreiben, das die Karte
oder die Control-Task des Panels nicht starten lässt, lässt die offenen
Werte und den Vermerk eines unterbrochenen Schreibens so, wie sie vor dem
Halten waren, und schließt die Schreibfreigabe.

Zwei Servos, die in jedem Feld gleich sind, das die Sitzung
nicht geschrieben hat, werden nicht unterschieden. Nach einem
Verbindungsverlust oder einem Start des Panels unter einer Sitzung sind die
Schreibvorgänge der Sitzung nicht bekannt, und der Vergleich findet nicht
statt.

Beim Aus- und Einschalten der Servoversorgung gehen das Sitzungsbackup
und die Liste der in dieser Sitzung geschriebenen Register verloren. Danach kann ein anderes Servo am Port
stecken. Das gilt, wenn die Versorgung während der Sitzung ausgeschaltet wird
(PD mini oder feste 5V des Carriers), wenn der Port einen
Versorgungszyklus ausführt oder wenn das Panel POWER_CYCLED statt LEAVE
sendet. Der Port ist dann in PWM, und die Liste zum Zurückspielen enthält
kein Backup der Sitzung. **VERBINDEN** beginnt eine Sitzung, deren Backup
das Servo ist, wie die erste **ALLES AUSLESEN** es vorfindet. Eine
Backup-Datei auf der Karte bleibt dort.

![Ein anderes Servo als das des Backups](img/de/servo-kst-swapped.png)

## Der Endlagenlauf

Der Endlagenlauf auf SERVO steuert die Servoprogrammierung automatisch,
wenn SERVO-TESTER einen Programmierport auswählt
([Servoverfahren](Servo-de.md#die-weggrenzen-des-servos-programmieren)).
Die erste Sitzung liest das Servo auch bei NUR SUCHEN aus: VERBINDEN
mit anschließendem Auslesen, dann VERLASSEN. Bei NUR SUCHEN wird ein Servo,
das nicht antwortet, ohne seine Werte gesucht ([Zuerst lesen](Servo-de.md#zuerst-lesen)). Mit SERVOPULSE auf 1000-2000 schreibt diese
Sitzung zudem PULSE LOWER 1000,0µs und PULSE UPPER 2000,0µs. Mit
SUCHEN + PROGRAMMIEREN ist jedes weitere Schreiben eine Sitzung: VERBINDEN mit seinem
Lesen, die Schreibfreigabe offen, LEFT ANGLE und RIGHT ANGLE
geschrieben und zurückgelesen, die Freigabe zu, VERLASSEN. Bei jedem Schritt werden offene Dialoge der Servoprogrammierung geschlossen. Ein Wert unter 50 wird trotz weicher Grenze ohne zusätzliche Warnseite
übernommen: Das Halten von 2s beim Start des Laufs bestätigt dies. Eine harte Grenze lehnt einen Wert ab wie eine Änderung,
und der Lauf endet. Ein Schreiben, das vor dem Senden abgelehnt wird,
schließt die Freigabe wieder, wie das Ende eines gesendeten Schreibens.

Das erste Schreiben des Laufs sichert die Backup-Datei, wie jedes erste
Schreiben. Eine spätere Sitzung des Laufs, deren Servo sich vom ersten Lesen
des Laufs höchstens in LEFT ANGLE, RIGHT ANGLE, PULSE LOWER und PULSE
UPPER unterscheidet, sichert
keine Datei: die erste Datei hält das Servo, wie der Lauf es vorfand. Eine
Sitzung nach dem Ende des Laufs gehört dem Bediener: ihr erstes Schreiben
sichert eine eigene Backup-Datei, wie das erste Schreiben jeder Sitzung. Nach einem Lauf, der nicht bestand, bringt
ZURÜCKSPIELEN die Werte davor zurück ([Servo: Die Werte vor einem fehlgeschlagenen Lauf](Servo-de.md#die-werte-vor-einem-fehlgeschlagenen-lauf)). Solange der Lauf den Port hält, nennen die Taste PORT
und das Feld des Laufs ihn: `GPIO 13 PROG-PORT 1`.

Jede Sitzung des Laufs fordert 5000mV, mit und ohne PD mini, was
PROGRAMMIERSPANNUNG auch hält oder diese Seite beim Öffnen geladen hat
([Servo: Die 5,0V des Laufs](Servo-de.md#die-50v-des-laufs)). Speist ein
PD mini das Servo, stellt START es auf 5,0V, und es bleibt nach dem Lauf
auf 5,0V eingestellt, sein Ausgang aus. Das Ende des Laufs gibt der Programmierung Spannung und Strom
zurück, die sie vor dem ersten VERBINDEN des Laufs hielt und die die
eigenen Sitzungen dieser Seite verwenden.

Jede Sitzung des Laufs folgt dem
[Versorgungszyklus](#der-versorgungszyklus) der Servoprogrammierung. Bei
eingeschaltetem Ausgang des PD mini schaltet jedes **VERBINDEN** ihn 1s
aus und wieder ein; **VERLASSEN** nach einem Schreiben ebenso. Auf dem
rbmod-Carrier übernimmt die feste 5V-Versorgung der Programmierports
diese Zyklen. Die Prüfung nach dem Schreiben sucht deshalb mit den
bereits wirksamen neuen Werten. Ohne eine dieser schaltbaren
Versorgungen sind SUCHEN + PROGRAMMIEREN und SERVOPULSE auf 1000-2000
nicht verfügbar. Die linke Karte von LIMIT RUN zeigt
`NUR DIE SUCHE LÄUFT: PROGRAMMIEREN BRAUCHT EINEN PD MINI`; der Lauf liest das
Servo nur aus und sucht. Der Bericht nennt den ausgelesenen Wert von
20k_sel; er bestimmt nicht den Servotyp.

Ein Lauf, der in einer Sitzung abgebrochen wird, lässt den Port im
Programmiermodus mit den zuletzt geschriebenen Werten. VERLASSEN gibt ihn
an PWM zurück; VERBINDEN und ALLES AUSLESEN bieten das Zurückspielen an. Ein
Lauf, der in einer Sitzung nicht besteht, gibt den Port selbst mit
VERLASSEN zurück, und sein Feld bleibt auf der linken Karte. Der Teil des
Laufs im Programmierer, mit den Netzteilwerten, die er hält, endet, sobald
dieses VERLASSEN vorbei ist. Ein VERLASSEN, das scheitert, lässt den Port
im Programmiermodus, und der Programmierer öffnet sich auf der linken
Karte.

Ein AS5600, ab dem Start des Laufs in Gebrauch, das in einer Sitzung verstummt,
beendet den Lauf wie in einer Suche: nach mehr als 300ms, oder bei einer zweiten
Lücke weniger als 10s nach dem Beginn der ersten, als Fehler ([Servo,
Schutzmechanismen](Servo-de.md#schutzmechanismen)). Der Port bleibt im
Programmiermodus wie bei jedem Abbruch in einer Sitzung, und SERVO, für die
Sitzung schon AUS, wird nicht erneut ausgeschaltet.

## Weiteres

![WEITERES](img/de/servo-kst-more.png)

- **PRÜFEN** liest alle Register und vergleicht sie mit dem gehaltenen
  Abbild: `Prüfung erfolgreich. Das Servo enthält die ausgelesenen Werte.` oder die Zahl der
  abweichenden Register.
- **ÄNDERUNGEN VERWERFEN** setzt den Entwurf auf die Werte des Servos
  zurück.
- **PAIRING LÖSEN**, bei [KST EXPERT MODE](#expertenmodus) EIN, setzt
  Register 1D auf 00, nach 2s Halten. Was das Servo mit dem Wert tut, ist nicht bekannt. Das
  Zurückspielen des Backups der Sitzung setzt ihn zurück.

![Das Pairing lösen](img/de/servo-kst-release.png)

## Ein unterbrochenes Schreiben

Ein Schreibvorgang gilt als unterbrochen, wenn die Verbindung ausfällt,
der IOmcu oder das Panel neu startet, **ABBRECHEN** oder ein Stopp ihn
beendet oder kein Ergebnis [rechtzeitig](#stopps-und-ausfälle) eintrifft.
Der vor dem Schreiben angelegte Vermerk bleibt erhalten. Auf der Karte
übersteht er auch ein Aus- und Einschalten des Prüfstands.

![Ein unterbrochenes Schreiben](img/de/servo-kst-doubt.png)

`Schreiben wurde unterbrochen. Die Einstellungen können unvollständig sein.` bleibt stehen,
bis das Servo gelesen ist, darunter der Pin des Schreibens: `Benutze das Servo nicht. Schließe es an GPIO 13 an und tippe auf ALLES AUSLESEN.` Ein Vermerk ohne Pin nennt
stattdessen den Port: `Benutze das Servo nicht. Schließe es an Port 1 an und tippe auf ALLES AUSLESEN.` Alle Bedienelemente sind gesperrt, außer **VERBINDEN**, **ALLES AUSLESEN**,
**ZURÜCKSPIELEN** und **VERLASSEN**. Beim Auslesen werden die
Servowerte mit dem Vermerk verglichen:

| Das Servo hält | Meldung | Danach |
| --- | --- | --- |
| das Abbild vor dem Schreiben | `Ist dies das Servo, dessen Schreibvorgang an GPIO 13 unterbrochen wurde?` `Es enthält die alten Werte. Ist es dasselbe Servo, verwirf den Vermerk unter ZURÜCKSPIELEN.` | der Vermerk bleibt, bis er verworfen wird |
| das Abbild, das das Schreiben hinterlassen sollte | `Ist dies das Servo, dessen Schreibvorgang an GPIO 13 unterbrochen wurde?` `Es enthält die neuen Werte. Ist es dasselbe Servo, verwirf den Vermerk unter ZURÜCKSPIELEN.` | der Vermerk bleibt, bis er verworfen wird |
| etwas anderes | `Das Servo enthält alte und neue Werte gemischt.` `Benutze dieses Servo nicht. Spiele das Backup mit ZURÜCKSPIELEN zurück.` | **ZURÜCKSPIELEN** bietet das Backup der Sitzung an, solange die Sitzung lebt, und `Werte vor dem unterbrochenen Schreibvorgang.` |

![Das Servo hält eine Mischung](img/de/servo-kst-journal.png)

`Verwirf den Vermerk zum unterbrochenen Schreibvorgang.` in der Liste entfernt den
Vermerk ohne ein Schreiben.

Ein Servo, das Register für Register das Abbild vor dem Schreiben oder das
Abbild hält, das das Schreiben hinterlassen sollte, ist entweder das Servo
des Schreibens oder ein zweites Servo mit denselben Einstellungen. Das
Panel kann die beiden nicht unterscheiden und fragt. Die zwei Zeilen
bleiben auf dem Tab SERVO stehen, die Schreibfreigabe öffnet nicht, und
kein Schreiben, kein Zurückspielen und kein Lösen des Pairings wird
gesendet. Ist es das Servo des Schreibens, beendet `Verwirf den Vermerk zum unterbrochenen Schreibvorgang.` in der Liste die Frage. Ist es das
nicht, behält **VERLASSEN** den Vermerk für das Servo des Schreibens.

Der Vermerk gehört zu einem Servo. Ein Servo, das an einem anderen Port
gelesen wird, auch an dem mit derselben Nummer eines Servo Moduls oder des Prüfstands, ist nicht dieses Servo, und ebenso wenig eines mit einem
Register, das weder den Wert des Abbilds vor dem Schreiben noch den Wert
hält, den das Schreiben hinterlassen sollte: `Der unterbrochene Schreibvorgang betraf ein anderes Servo.` `Es war an GPIO 13 angeschlossen. Verwirf den Vermerk unter ZURÜCKSPIELEN.` Bei einem Vermerk ohne Pin nennt die Zeile den Port: `Es war an
Port 1 angeschlossen. Verwirf den Vermerk unter ZURÜCKSPIELEN.` Solange das steht, wird nichts zurückgespielt, geändert oder
geschrieben, und **ZURÜCKSPIELEN** enthält nur den Eintrag zum Verwerfen.
**VERLASSEN** und ein **VERBINDEN** des Servos des Schreibens bringen den
Vergleich von oben. Ein Register ist ausgenommen: das Register mit dem niederwertigen Teil
eines geänderten Felds, das sich über zwei Register erstreckt. Der
Schreibplan kann es vorübergehend auf einen dritten Wert setzen.

Der Vergleich findet statt, wenn das Servo gelesen wird und wenn der
Vermerk geladen wird: ein Vermerk von einer Karte, die mit einem schon
gelesenen Servo eingebunden wird, wird sofort mit diesem Servo verglichen.
Ein Zurückspielen des Backups der Sitzung ohne gelesenes Servo gehört nicht
zu einem gehaltenen Vermerk: der Vermerk bleibt, wie er ist, auf dem Panel
und auf der Karte. Ohne gehaltenen Vermerk legt ein solches Zurückspielen
seinen eigenen an, mit dem Backup als dem Abbild, das das Servo halten
soll. Ein Vermerk, der ohne eingehängte Karte entsteht, wird auf eine
später eingehängte Karte geschrieben.

![Ein anderes Servo als das des Vermerks](img/de/servo-kst-other.png)

Max. Duty liegt in den Registern 01 und 02. Wird das Schreiben zwischen
diesen Registern unterbrochen, kann das verbleibende Abbild ein hartes
Limit verletzen. Das Zurückspielen aus dem Panel ist ein geprüftes
Schreiben und lässt sich von einem solchen Abbild aus nicht starten.
Das Sitzungsbackup im IOmcu lässt sich dagegen zurückspielen. Nach einem
Neustart des IOmcu fehlt dieses Backup: Die Servoprogrammierung kann das
Servo dann auslesen, aber nichts darauf schreiben.

## Verlassen

**VERLASSEN**, oder das Home-Feld im Programmiermodus, verlangt, die
Sitzung zu beenden und den Port an Servo-PWM zurückzugeben. Nach einem Schreiben, Zurückspielen oder Lösen des Pairings führt der
Weg bei schaltbarer Servoversorgung (PD mini oder feste 5V des Carriers)
über [den Versorgungszyklus](#der-versorgungszyklus): Der Ausgang bleibt
1000ms aus und wird dann eingeschaltet. Die Leitung bleibt 1000ms und
anschließend für **WARTEZEIT VOR PWM** auf Low, bevor PWM beginnt. In jedem anderen Fall verlässt
der Programmierer ohne Aus- und Einschalten der Versorgung: das Servo
bleibt versorgt, der Ausgang eines PD mini bleibt mit seiner Spannung und
Stromgrenze an, und das Signal des Testers folgt auf demselben Port. Ob ein Servo nach einer Sitzung mit Frames, aber ohne Schreibvorgang,
ohne vorheriges Ausschalten seiner Versorgung auf PWM reagiert, ist
nicht gemessen.

Wird SERVO verlassen, während ein **VERBINDEN** läuft, also sein
Versorgungszyklus, sein Einstieg oder das folgende Lesen, wird es
abgebrochen: Der Port geht zurück in Servo-PWM, und der Ausgang des PD mini
oder PROG 5V des Carriers geht sofort aus. Am Port eines Servo Moduls,
dessen Versorgung das Verlassen nicht schaltet, laufen ein begonnener
Einstieg und ein begonnenes Lesen zu Ende, und der Port geht danach zurück in
Servo-PWM: Nach einem abgebrochenen Lesen nimmt der IOmcu kein VERLASSEN an.
Ein **VERBINDEN** vor seinem Einstieg wird abgebrochen, und sein Zyklus
schaltet nichts mehr ein. Ein Servo, das kein Lesen beantwortet, verliert
seine Versorgung, und sie bleibt aus. Bei gesetztem STOP behält der Port
seine Sitzung; er wird freigegeben, wenn STOP innerhalb von 10s nach dem
Verlassen gelöst wird. Wird SERVO vor dem Ende des Lesens wieder
angezeigt, bleibt die Sitzung.

Wird SERVO mit einer offenen Sitzung verlassen, wird kein VERLASSEN
gesendet. Die Sitzung läuft weiter und belegt den Port. Eine Versorgung, die
SERVO eingeschaltet hat, der Ausgang des PD mini oder PROG 5V des Carriers
(mit NETZTEIL EIN, mit SERVO EIN, mit einem Test oder mit **VERBINDEN**), gehört dem
Bildschirm SERVO, und solange der Port ihn hält, bleibt der Ausgang nach
dem Verlassen von SERVO an: ein OFF würde die Sitzung beenden und ein
Schreiben auf der Leitung abschneiden. Ein ON, das SERVO verlangt hat und
das auf dem Weg ist, wenn der Port das Netzteil übernimmt, zählt als
eingeschaltet, auch wenn es erst nach dem Verlassen als an gemeldet wird.
Der Ausgang geht aus, wenn der Port loslässt, oder sofort in der Auszeit
eines Versorgungszyklus, der ihn dann nicht wieder einschaltet, außer SERVO
wird vorher wieder gezeigt. Nach
**VERLASSEN** auf SERVO bleibt der Ausgang an, bis SERVO verlassen wird.

PROGRAMMIERMODUS VERLASSEN öffnet mit
`Der Port wechselt zurück zu Servo-PWM. Die Versorgung bleibt unverändert.` und
`Das Servo erhält wieder das Testsignal und kann sich bewegen.`
Nach einem Schreiben mit schaltbarer Servoversorgung (PD mini oder feste 5V des Carriers) lautet die erste Zeile
`VERLASSEN schaltet die Versorgung 1s aus und wieder ein. Danach wechselt der Port zu Servo-PWM.`,
und **2s HALTEN ZUM VERLASSEN** sendet den Vorgang REBOOT des Ports statt
LEAVE. Nach einem Schreiben ohne schaltbare Servoversorgung ergänzt die Seite
`Die geschriebenen Werte werden erst nach Aus- und Einschalten der Servoversorgung wirksam.` Die Seite
warnt, bevor eine Sitzung endet, die ein unklares Servo noch zurückspielen
könnte. Ist kein Versorgungszyklus nötig, sendet **2s HALTEN ZUM VERLASSEN**
den Vorgang LEAVE des Ports, verfügbar ab Link-Version 4.15. Dieser
Vorgang sendet weder einen Frame an das Servo noch einen Befehl an seine
Versorgung. Der Port
hält seine Leitung für [**WARTEZEIT VOR PWM**](#die-versorgung) auf Low und
gibt den Pin dann an den PWM-Generator.

Ist kein Versorgungszyklus nötig, zeigt die Seite auch bei antwortendem
PD mini den Hinweis auf die unveränderte Versorgung.

![VERLASSEN mit einem PD mini](img/de/servo-kst-leave-supply.png)
![VERLASSEN ohne Geschriebenes](img/de/servo-kst-leave-plain.png)

Mit ungeschriebenen Änderungen beginnt die Seite mit
`Noch nicht geschriebene Änderungen gehen verloren.` und listet jede
Änderung mit Name, Wert des Servos und Wert des Entwurfs:
`BOOST: 300.0 -> 262.5us`, in der Reihenfolge der Reiter. Ein Wert, der
ein weiches Limit verletzt, steht in der Warnfarbe. Bei
[KST EXPERT MODE](#expertenmodus) AUS stehen die Werte, die die Reiter
verbergen, zuerst. Bei mehr Werten als Zeilen zählt die letzte dieser
Zeilen den Rest: `und 4 weitere`. Die Tasten heißen
**2s HALTEN: OHNE SCHREIBEN VERLASSEN** und **BLEIBEN**. **BLEIBEN**
schließt die Seite und behält die Änderungen. Das Halten verwirft die
Änderungen, schreibt nichts und verlässt wie oben. Bei einem unklaren
Servo behält die Seite `Noch nicht geschriebene Änderungen gehen verloren.`
ohne die Liste, und **BLEIBEN**.

![VERLASSEN mit drei ungeschriebenen Änderungen](img/de/servo-kst-leave.png)
![Das Halten von VERLASSEN nach 1s](img/de/servo-kst-leave-hold.png)

Die Zustandszeile zeigt
`Programmiermodus wird verlassen. PWM ist noch aus.`, und die
Bedienelemente des Testers bleiben aus, bis der Port PWM meldet. Die Taste
heißt **ABBRECHEN**, solange das Warten läuft. Danach steht
`Der Port ist wieder im Testermodus.`, und der Tester treibt den Port sofort,
mit **SERVO-TESTER** auf diesem Port und **PORT-PWM** ein. Das nächste
**VERBINDEN** beginnt eine neue Sitzung mit eigenem Lesen.

### Das Warten vor PWM

**WARTEZEIT VOR PWM** ist 0 bis 10.000ms, ab Werk 100ms. Ein
**VERLASSEN** durch den Versorgungszyklus wendet sie nach dem Zyklus an:
der Port hält die Leitung 1000ms auf Low, nachdem die Versorgung als
eingeschaltet gemeldet wird,
und dann für **WARTEZEIT VOR PWM** (IOmcu ab Link-Version 4.30). Das Tastenfeld
nimmt keinen Wert über 10.000ms an, und mit einem solchen wird kein
Verlassen gesendet. Ein Warten von 0ms endet beim nächsten Durchlauf des
IOmcu. Die Restzeit eines laufenden Wartens wird nicht angezeigt.
Die für ein Servo nötige Wartezeit ist nicht gemessen.

| Während des Wartens | Wirkung |
| --- | --- |
| **ABBRECHEN** | der Port bleibt im Programmiermodus, die Sitzung wie zuvor; `VERLASSEN wurde vor dem Ende der Wartezeit unterbrochen: Prüfe das Servo vor dem Einsatz.`; **VERLASSEN** wird sofort wieder angenommen |
| **STOP** oder ein Ausschalten am Prüfstand, keine schaltbare Servoversorgung | dieselbe Zeile; der Port bleibt im Programmiermodus und verlangt **ALLES AUSLESEN** |
| Die Servoversorgung meldet ihren Ausgang als aus oder wird ausgeschaltet: **STOP** bei schaltbarer Versorgung oder deren eigener Schutz | dieselbe Zeile; die Versorgung bleibt 1000ms aus, dann ist der Port in PWM |
| Der Link fällt aus | wie [ein Ausfall des Links](#stopps-und-ausfälle) |

Während des Wartens nach dem Versorgungszyklus lautet die Zustandszeile
ebenso `Programmiermodus wird verlassen. PWM ist noch aus.` Der Zyklus ist
gelaufen: die geschriebenen Werte wirken ab diesem Einschalten.

| Während des Wartens nach dem Versorgungszyklus | Wirkung |
| --- | --- |
| **ABBRECHEN** | der Port bleibt im Programmiermodus, die Leitung auf Low und der Ausgang an; `VERLASSEN wurde vor dem Ende der Wartezeit unterbrochen: Prüfe das Servo vor dem Einsatz.` Das Servo ist außerhalb des Programmiermodus, und die Sitzung hält kein Servo; **VERLASSEN** wird sofort wieder angenommen und verlässt ohne zweiten Zyklus, nach **WARTEZEIT VOR PWM** |
| **STOP** | der Port gibt den Pin frei und ist in PWM; der Ausgang ist aus; die Zeile von STOP |
| Die Servoversorgung meldet ihren Ausgang als aus oder wird ausgeschaltet | der Port ist sofort in PWM; `Der Versorgungszyklus wurde gestoppt, der PD mini ist aus: Schalte ihn auf SUPPLY ein.`, mit PROG 5V oder der Schiene des Servo Moduls, wo der Port daran hängt |
| Der Link fällt aus | der Port ist in PWM, der Ausgang aus |

### Ein Port, der nicht verlassen wird

Der Port lehnt ein Verlassen ab, solange er ein Lesen verlangt oder ein
Servo hält, das ein Schreiben unklar hinterlassen hat.

| Der Port | Schaltbare Servoversorgung verfügbar | Zeile | Ausweg |
| --- | --- | --- | --- |
| verlangt nach einem Stopp oder Abbruch ein Lesen | ja | `Lies zuerst das Servo aus. Tippe auf ALLES AUSLESEN.` | **ALLES AUSLESEN**, dann **VERLASSEN**; oder **STOP**, das die Versorgung ausschaltet |
| hält ein unklares Servo | ja | `Was im Servo steht, ist unklar, der Port bleibt belegt. Nutze zuerst ZURÜCKSPIELEN.` und `STOP beendet die Sitzung und schaltet die Versorgung aus.` | **ZURÜCKSPIELEN**, dann **VERLASSEN**; oder **STOP** |
| eines von beiden | nein | `Der Port ist wieder im Testermodus.` und `Sitzungszustand war unklar. PWM startet ohne Wartezeit.` | keiner nötig: der Port ist in PWM |

Ohne schaltbare Servoversorgung kann **STOP** das Servo nicht
ausschalten; der Port bleibt im Programmiermodus. Antwortet das Servo
nicht, kann ALLES AUSLESEN nicht abgeschlossen werden. Das Panel
sendet dann POWER_CYCLED statt LEAVE. In diesem Fall ändert der Vorgang
nur den Portzustand: kein Frame, keine Wartezeit und keine Änderung an
der externen Servoversorgung. Der Vermerk eines unterbrochenen
Schreibvorgangs bleibt für die nächste Sitzung erhalten.

### Ein IOmcu vor Link-Version 4.15

Die Link-Versionen 4.13 und 4.14 haben kein LEAVE. Das Panel sendet ihnen
keines.

| Ein PD mini antwortet | Das Panel | Zeilen |
| --- | --- | --- |
| nein | sendet POWER_CYCLED, das nur den Zustand des Ports ändert; der Port ist ohne Warten in PWM | `Der Port ist wieder im Testermodus.` und `PWM startet ohne Wartezeit: Aktualisiere den IOmcu (0.17.0) dafür.` |
| ja | sendet nichts: beide Vorgänge dieser Versionen für den Schritt schalten die Versorgung aus und wieder ein. Die Sitzung bleibt | `Verlassen mit PD mini erfordert IOmcu-Firmware ab 0.17.0.` und `STOP beendet die Sitzung und schaltet die Versorgung aus.` |

Mit einem PD mini an einem solchen IOmcu beendet **STOP** oder der
ausgeschaltete Ausgang der Versorgung die Sitzung: die Versorgung bleibt
1000ms aus, und der Port ist wieder in PWM.

### Ein IOmcu vor Link-Version 4.30

Die Link-Versionen 4.15 bis 4.29 haben kein Warten nach dem
Versorgungszyklus. Das Panel sendet einem solchen IOmcu den Zyklus ohne zusätzliche
Wartezeit. Der Port wechselt 1000ms nach der Meldung, dass die Versorgung
eingeschaltet ist, zu PWM, unabhängig von **WARTEZEIT VOR PWM**. Steht **WARTEZEIT VOR PWM** über 0,
lautet die Meldung danach
`Versorgung 1s aus- und eingeschaltet. Die geschriebenen Werte sind wirksam.` und
`WARTEN VOR PWM wirkte nicht: Aktualisiere den IOmcu, um es zu nutzen.`
Bei 0ms ist es die Meldung eines IOmcu mit 4.30.

## Stopps und Ausfälle

| Ereignis | Wirkung |
| --- | --- |
| **STOP**, ein gesetzter Stopp des Prüfstands | der laufende Vorgang endet nach dem Frame auf der Leitung, höchstens 12ms; die Schreibfreigabe schließt; `Gestoppt: Drücke STOP, dann halte ihn 2s. Dann VERBINDEN, bei belegtem Port ALLES AUSLESEN.`; der Port verlangt **ALLES AUSLESEN** vor allem anderen. Die schaltbare Servoversorgung (PD mini oder Carrier-5V) wird ausgeschaltet; 1000ms nach der Meldung, dass sie aus ist, kehrt der Port zu PWM zurück |
| **ABBRECHEN** | dasselbe, ohne den gesetzten Stopp |
| Der Link fällt weg | die Schreibfreigabe schließt, offene Seiten schließen; ein laufendes Schreiben ist [unterbrochen](#ein-unterbrochenes-schreiben) |
| Ein Fehler des Prüfstands ([Sicherheit, Fehler](Safety-de.md#fehler)) oder ein Vorgang, der in einer Störung des Servos oder der Leitung endet: kein Servo, ein fehlgeschlagenes Auslesen, geänderte Servowerte, ein Schreibvorgang, der fehlgeschlagen, zurückgesetzt oder unvollständig geblieben ist, eine Prüfung mit Abweichung, ein Fehler des Treibers | ein laufender Schreibvorgang endet zuerst einschließlich seiner Kontrolllesungen: der IOmcu hält die Versorgung bis dahin und 150ms danach an, höchstens 10.000ms; das anschließende vollständige Auslesen wird abgebrochen. Danach wird die schaltbare Servoversorgung ausgeschaltet; der Port erkennt dies und hält sie 1000ms ausgeschaltet und ist wieder in PWM: `Das Programmieren endete, Versorgung aus oder IOmcu neu gestartet.` Ein IOmcu älter als Link 4.31 lässt die Versorgung an ([Die Versorgung eines Programmierports](Safety-de.md#die-versorgung-eines-programmierports)) |
| Der IOmcu startet neu | seine Sitzung und sein Backup sind weg; `IOmcu neu gestartet. VERBINDEN, dann ALLES AUSLESEN.` und `Schalte zuerst die Servoversorgung aus und wieder ein.`: der Port ist in PWM, und das Servo wurde nicht aus dem Programmiermodus geführt |
| Der Port liest PWM bei gelesenem Servo, erfolgtem Schreiben oder verlangtem Lesen, und kein Kommando des Programmierers hat ihn dorthin gebracht | die Werte des Servos und das Backup sind auf dem Panel weg; `Das Programmieren endete, Versorgung aus oder IOmcu neu gestartet.` und `Schalte die Servoversorgung aus und ein, dann VERBINDEN.` Ein Vorgang, der in derselben Ablesung endete, behält seine eigene Zeile |
| Die Control-Task des Panels nimmt 2s kein Kommando an | nichts wird gesendet; `Kein Ergebnis vom IOmcu. Tippe auf ALLES AUSLESEN.` Das Kommando ist zurückgezogen: die Control-Task verwirft es, wenn es die Warteschlange verlässt, wie spät auch immer |
| Der IOmcu lehnt einen Austausch eines Vorgangs ab, den er angenommen hat | die Zeile der Ablehnung; die Werte auf dem Panel werden bis zum Abschluss von **ALLES AUSLESEN** nicht geändert, gespeichert oder geschrieben |
| 3 Austausche mit dem IOmcu in Folge bleiben unbeantwortet | `Keine Antwort vom IOmcu. Tippe auf ALLES AUSLESEN.`; nach einem Lesen oder Prüfen werden die Werte auf dem Panel bis zum Abschluss von **ALLES AUSLESEN** nicht geändert, gespeichert oder geschrieben |
| 30s kein Ergebnis eines Vorgangs, gezählt ab der letzten Meldung des Ports, dass der Vorgang läuft oder plant, oder 120s ab seinem Start, wie lange der Port ihn auch als laufend meldet | der Vorgang wird abgebrochen; `Kein Ergebnis vom IOmcu. Tippe auf ALLES AUSLESEN.`; die Werte auf dem Panel werden bis zum Abschluss von **ALLES AUSLESEN** nicht geändert, gespeichert oder geschrieben; ein Schreiben ist [unterbrochen](#ein-unterbrochenes-schreiben) |
| Das Ergebnis eines Vorgangs kommt, auf den der Programmierer aufgehört hat zu warten | es beendet keinen anderen Vorgang: ein Ergebnis zählt für die Anfrage, deren Nummer es trägt. **ABBRECHEN** erreicht einen Vorgang, den der Port noch als laufend meldet |
| Der IOmcu meldet ein Ergebnis, eine Ablehnung oder einen Ausgang, für den dieses Panel keine Zeile hat | `Dieses Panel kennt die Antwort des IOmcu nicht: Aktualisiere das Panel (Code 255).`, mit der Nummer des Codes; ein Ergebnis wird als fehlgeschlagener Vorgang behandelt |

Jede Ablehnung des Ports und jedes Ergebnis der Sitzung hat eine eigene
Meldung. [Die Link-Page](LinkKST-de.md) listet die
Codes.

## Einschränkungen

- Ein laufendes Schreiben zeigt die Zahl der Register, die es setzt, und
  die gesendeten Frames. Das Register, das gerade geschrieben wird, steht
  nicht auf der Link-Page und wird nicht gezeigt. Ein Zurückspielen des
  Backups der Sitzung und ein Lösen des Pairings zeigen nur die Frames.
- Die Bildschirme schreiben `us` für µs: die Schrift hat kein
  Mikro-Zeichen.
- Die Zeile BEWEGEN BEI SIGNALVERLUST ist übersetzt; die anderen Felder
  tragen die Namen des Hersteller-Tools.
- Der Vermerk eines unterbrochenen Schreibvorgangs wird beim Start des
  Panels von der Karte gelesen, bei einer später eingesteckten Karte beim
  Einbinden durch die Servoprogrammierung. Ein bereits im Panel vorhandener
  Vermerk bleibt vor und nach dem erneuten Auslesen des Servos erhalten.
  Ein Vermerk auf der neu eingebundenen Karte wird dann nicht geladen;
  der nächste auf die Karte geschriebene Vermerk ersetzt ihn.
- Der Kartensteckplatz wird beim Öffnen der Servoprogrammierung, beim
  Antippen einer Aktion sowie beim Drücken und beim vollständigen
  2s-Halten von **n WERTE SCHREIBEN** geprüft, nicht fortlaufend.
- Ist der IOmcu ohne Versorgung und das Servo aus einer anderen
  Versorgung gespeist, überschreitet ein Servo, das die Signalleitung über
  3,63V treibt, den für GPIO 13 spezifizierten Wert
  ([der Signalpegel](#der-signalpegel)).
- Wie lange ein Einbindeversuch ohne Karte den Bildschirm anhält, ist nicht
  gemessen.
- Versorgt der PD mini die Programmierports, bleiben seine Grenzen und
  Abschalteinstellungen auf SUPPLY während einer Sitzung änderbar.
  Die Sollwerte und **NETZTEIL EIN** sind gesperrt.
- Auf Platinen ohne feste Carrier-5V sind mit dem simulierten Netzteil
  (kein PD mini angeschlossen) dieselben Bedienelemente gedimmt. Die
  tatsächlich angeschlossene externe Servoversorgung lässt sich damit
  nicht steuern.
- Die Taste PORT und die Segmente **SERVO-TESTER** und **PORT-PWM** folgen dem Zustand des Ports
  einen Frame des Bildschirms nach der Control-Task. Die Control-Task hält
  die Seite des Ports und die Kommandos des Testers nach ihrer eigenen
  Lesung des Ports.
- Der Code des Panels in `firmware/panel/main/` ist nicht in der Host-Suite: die Warteschlange der Kommandos zwischen Bildschirm und
  Control-Task, die Stelle, an der die Control-Task ein zurückgezogenes
  Kommando verwirft, die Übergabe des Portzustands an die Seite und den
  Tester, und die Dateiaufrufe der Karte.
- Ob ein Servo nach einer Sitzung ohne Schreiben PWM folgt, bevor seine
  Versorgung aus war, ist nicht gemessen. Der Programmierer verlässt eine
  solche Sitzung ohne Versorgungszyklus.
- **PRÜFEN** nach einem Schreiben liest die Register im Programmiermodus,
  vor dem Einschalten, ab dem die Werte wirken. Es zeigt nicht, wonach das
  Servo handelt; ein **VERBINDEN** nach **VERLASSEN** liest das.
- Ein **VERLASSEN** durch den Versorgungszyklus an einem IOmcu vor
  Link-Version 4.30 hält die Leitung 1000ms auf Low, nachdem die
  Versorgung an liest, und wendet **WARTEZEIT VOR PWM** nicht an.
- Die gewählte Ausschaltzeit beträgt 1000ms. Die kürzeste Zeit ohne
  Spannung, die den Programmiermodus beendet oder einen geschriebenen Wert
  wirken lässt, ist nicht gemessen; 4s und mehr wirkten an einem Chaservo.
  Ob KST-Servos den Zyklus brauchen wie das Chaservo, ist nicht gemessen.
- Ohne PD mini oder schaltbare Carrier-Versorgung schaltest du das Servo
  von Hand 1s vor dem Sync ein. Die
  längste Zeit nach einem Einschalten, in der ein Servo den Sync noch
  annimmt, ist nicht gemessen.
- Der unter **TYP** gesetzte Typ ist die Angabe des Bedieners. Das Panel
  kann ihn nicht prüfen: kein Register hält die Serie.
- Antwortet ein PD mini an einem IOmcu vor Link-Version 4.15, wird
  der Port nicht aus dem Programmierer verlassen: **STOP** oder der
  ausgeschaltete Ausgang der Versorgung beendet die Sitzung, mit
  ausgeschalteter Versorgung.
- Bei schaltbarer Servoversorgung lässt sich ein Port mit unklarem
  Servozustand durch
  **ZURÜCKSPIELEN** und **VERLASSEN** freigeben, oder durch **STOP** mit
  ausgeschalteter Versorgung.
- **WARTEZEIT VOR PWM** wird von einem IOmcu vor Link-Version 4.15 nicht
  angewendet, nach dem Versorgungszyklus nicht von einem vor 4.30, und
  nicht beim Verlassen eines unklaren Ports ohne schaltbare Servoversorgung.
  Die für ein Servo nötige Wartezeit ist nicht gemessen. Die Restzeit
  eines laufenden Wartens wird nicht angezeigt.
- Ohne PD mini werden die Programmierspannung und die Stromgrenze nicht
  angewendet.
- Der Fehlercode, den das Dateisystem der Karte bei einer
  schreibgeschützten Karte liefert, ist nicht bekannt. Ein anderer Code
  als schreibgeschütztes Dateisystem, Zugriff verweigert und Operation
  nicht erlaubt zeigt `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Lege sie neu ein.` statt
  `Nicht gespeichert: Nimm den Schreibschutz weg. Hilft das nicht, prüfe BENCH/KST/CONF am Computer.`
- Die Vorgabenamen enden bei `KST999`. Ist dieser Name vergeben, wird die
  nächste freie Nummer vorgeschlagen, und die höchste Nummer ist dann nicht
  die neueste Datei.
- Eine Seite hinter den ersten 64 Dateien liest das Verzeichnis je
  64 Dateien davor ein weiteres Mal. Die Zeit dafür ist nicht gemessen;
  das Panel wartet 5s auf eine Seite.
- Ein Schreiben ohne Karte hinterlässt keine Backup-Datei. Das Backup der
  Sitzung ist dann die einzige Kopie des Servos, wie es vorgefunden wurde,
  und endet mit **VERLASSEN**, einem Neustart des IOmcu oder einem
  Stromausfall des Prüfstands.
- Das erste Schreiben einer Sitzung mit eingehängter Karte braucht freien
  Platz auf ihr.
- Eine Servodatei trägt den Servotyp, den der Bediener gesetzt hat, V6
  oder V8, und keine weitere Identität. Die Datei eines V8-Servos lädt in
  jedes als V8 gesetzte Servo.
- Eine Servodatei spielt nur die änderbaren Felder zurück:
  [was sie nicht zurückspielt](#was-eine-datei-nicht-zurückspielt).
- Die Liste zeigt 5 Dateien je Seite, nach Namen sortiert, und hat keine
  Suche. Dateien werden auf dem Panel nicht entfernt oder umbenannt.
- Der Vermerk eines unterbrochenen Schreibens nennt seinen Port und hält
  die Werte des Servos. Ein zweites Servo an diesem Port, dessen 32 Register
  dem Abbild vor dem Schreiben oder dem Abbild gleichen, das das Schreiben
  hinterlassen sollte, wird vom ersten nicht unterschieden: das Panel
  fragt, und die Antwort gibt der Bediener.
- Ohne Karte geht der Vermerk eines Schreibens beim Ausschalten verloren.
- Eine eingehängte Karte, die den Vermerk nicht annimmt, verhindert jedes
  Schreiben: eine nach dem Einhängen gezogene Karte, eine schreibgeschützte
  Karte oder eine Karte, auf der `BENCH/KST/CONF/KST.TXT` oder
  `BENCH/KST/CONF/KST.NEW` ein Ordner ist oder eine Ebene von
  `BENCH/KST/CONF` eine Datei. Jeder Versuch endet mit `Die Karte nahm die Datei nicht an, nichts ins Servo geschrieben. Prüfe die Karte.` Das Panel hält eine solche Karte eingehängt, außer einer entnommenen, die der nächste Blick auf den Steckplatz freigibt ([Bildschirme](Screens-bench-de.md#das-format-der-sd-karte)). Ein ohne
  Karte gestartetes Panel hält den Vermerk im Speicher und schreibt.
- Der Vermerk eines beendeten Schreibens wird auf der Karte nach dem
  Schreiben gelöscht, durch ein eigenes Schreiben der Datei, das alle 5s
  wiederholt wird, bis die Karte es annimmt. Ein Stromausfall davor lässt
  den Vermerk eines beendeten Schreibens stehen: beim nächsten Lesen fragt
  das Panel, ob das Servo das des Vermerks ist.
- Der beim Einschalten gefundene Vermerk eines unterbrochenen Schreibens
  wird nur im Programmierer gezeigt; kein anderer Bildschirm meldet ihn.
- Ein Servo, dessen gelesenes Abbild ein hartes Limit verletzt, lässt sich
  lesen und speichern. Ein Schreiben darauf wird abgelehnt.
- LEFT ANGLE und RIGHT ANGLE sind die Zahlen des Hersteller-Tools; ihre
  Einheit ist nicht bekannt.
- Die Versorgungsspannung, die ein Servo im Programmiermodus braucht, ist
  nicht gemessen. Die Untergrenze ist 4,8V.
- Eine Sitzung hat kein Zeitlimit im Leerlauf. Von **VERBINDEN** bis
  **VERLASSEN** belegt sie den Port. Das Servo bleibt im Programmiermodus,
  seine schaltbare Versorgung bleibt an, auch die festen 5V des Carriers.
  Ein Seitenwechsel beendet die Sitzung nicht. Sie läuft, solange der
  Prüfstand versorgt ist, sofern sie nicht durch **STOP**, Link-Ausfall
  oder Ausschalten der Servoversorgung beendet wird.
- Eine Karte, die im Betrieb eingesteckt wird, liest die Task, die den
  Bildschirm zeichnet. Der Bildschirm ändert sich für die Dauer dieses
  Lesens nicht und nimmt keine Berührung an. Die Dauer ist nicht gemessen.
- Die 120s, die ein Vorgang ab seinem Start hat, sind gewählt. Wie lange
  das längste Schreiben an einem Servo dauert, ist nicht gemessen.

## Offene Messungen

Die Punkte 2, 4 und 7 enthalten Beobachtungen aus einer Sitzung am
Prüfstand mit einem Chaservo (2026-10-16). Punkt 14 beschreibt
Beobachtungen an V8-Servos, deren Modelle nicht notiert wurden.
Die übrigen Messungen stehen noch aus.

1. Die Elektrik der Leitung auf dem Pfad des Ports: Pegel von Prüfstand und
   Servo, welche Seite die Leitung in Ruhe auf Low hält, der Pull-down, die
   Ausgangsimpedanz des Servos und die Zeit, in der beide Seiten treiben.
2. Der Zustand des Motors im Programmiermodus. Ein geschriebener Wert
   wirkt nicht sofort: ein Chaservo handelte nach LEFT ANGLE und RIGHT
   ANGLE erst, nachdem seine Versorgung aus und wieder an war. Andere
   Register sind nicht gemessen.
3. Was das Servo im Programmiermodus mit einem PWM-Puls tut und außerhalb
   davon mit einem Frame.
4. Persistenz: ein geschriebener Wert überstand an einem Chaservo ein Aus-
   und Einschalten. Mehr als ein Zyklus und ein Commit-Schritt sind nicht
   gemessen.
5. Zuverlässigkeit des Schreibens: 1000 Schreibvorgänge mit Rücklesen, die
   Zahl der nicht übernommenen, die Zahl der ungefragt geänderten Register,
   die Streuung der Antwortverzögerung.
6. Die Lesefehlerrate an 1m Leitung, während andere Servos an
   benachbarten Ausgängen laufen: 100.000 Lesungen.
7. Das Timing von Einstieg und Ausstieg. Ein Chaservo trat nur aus einem
   Einschalten in den Programmiermodus ein, mit dem Sync 1000ms danach, und
   folgte nach einem Schreiben keinem PWM, bis seine Versorgung 4s oder
   länger aus war. Offen: die kürzeste Zeit ohne Spannung, die längste Zeit
   nach einem Einschalten, in der ein Servo den Sync annimmt, ob ein Servo
   nach einer Sitzung ohne Schreiben PWM folgt, das Warten, das es vor dem
   ersten Puls braucht, und KST-Servos.
8. Die Wirkung jeder änderbaren Einstellung an einem Servo, das beschädigt
   werden darf: Position, Stellzeit, Blockierstrom, Ruhestrom und Schwingen
   in Abhängigkeit vom Einstellwert.
9. Die Toleranz der Senderate um 25,40µs je Halbzelle und die kürzeste
   Pause zwischen Frames, die das Servo annimmt.
10. Ein zweites Servo desselben Typs und andere Generationen: Fingerprint,
    Antworttiming, Halbzelle.
11. Offene Kodierungen: die Konstanten von NEUTRAL, die 2 unbestätigten
    STRETCH-Codes, die Winkelfelder im Modus Gyro Servo und ob das
    Hersteller-Tool die Bereiche erzwingt, die es beschriftet.
12. Ein hier geschriebenes Servo wird vom Hersteller-Tool mit dessen Karte
    gelesen.
13. Der Typ des Servos, von dem das Layout stammt.
14. 20k_sel unterscheidet die Generationen nicht zuverlässig. Bei den
    angeschlossenen V8-Flächenservos war das Bit gesetzt, wie für V6
    angegeben; bei einem V8-Servo, das kein Flächenservo ist, war es
    gelöscht. Die Modelle wurden nicht aufgezeichnet. Der Bediener
    wählt den Typ selbst.
15. Ein Speichern, ein Auflisten und ein Laden auf einer Karte: die Dauer
    jedes Vorgangs gegen die Grenze von 5s und eine Karte, die während
    eines Speicherns entfernt wird.

## Tests

`test_prog_link` prüft die Zielwahl des Panels und den Pulsschalter des Ports
für alle 16 Kombinationen aus gemeldeten und angeforderten Werten: einen Port
ohne Pin, einen Zielwechsel, der auf einen ruhenden Prüfstand wartet, einen
Neustart des IOmcu und einen von der Servoprogrammierung belegten Port.
`test_settings_screen` prüft gesperrte Einstellungen gegen jeden Aufruf, der sie
ändern könnte. `test_servo_target` prüft die beiden Bedienelemente des Eintrags
PROG-PORT von OUTPUTS. `test_kst_card` prüft die Dateiverwaltung mit einer Karte
im Arbeitsspeicher. `test_kst_prog` und `test_kst_prog_card` prüfen das Modell;
`test_kst_panel` und die zugehörigen Tests prüfen die Oberfläche. Beide nutzen
den Port des IOmcu, ein Versorgungsmodell und das Servomodell über den
Link-Dispatcher. Geprüft werden: die Bereiche der Versorgung an ihren Enden und
einen Schritt außerhalb, das Warten bei 0ms, 100ms, 10.000ms und 10.001ms als
Warten des Verlassens, ein Abbruch, ein Ausschalten und eine Versorgung, die im
Warten ausgeht, ein Verlassen an den Link-Versionen 4.13 und 4.14 mit und ohne
PD mini, **STOP** während eines Verlassens, jedes Limit an seiner Kante, das
Halten von 2s auf beiden Seiten der Schwelle, jede Ablehnung und jedes Ergebnis
mit seiner Zeile in beiden Sprachen, das 2s-Halten des Schreibens (ein Tipp, ein
Loslassen vor 2s und ein Halten von 2s, auf dem Reiter und in der Fußzeile),
eine Ablehnung beim Druck, die Zeilen von PROGRAMMIERMODUS VERLASSEN mit
ungeschriebenen Änderungen für 1 Wert, für mehr Werte als Zeilen und für einen
Wert über einem weichen Limit, **ABBRECHEN**, das die Änderungen behält, und das
Halten, das sie verwirft, ein weiches Limit, das für einen Wert weiter vom Wert
des Servos erneut gefragt wird, die Zustandszeile und die Zeile des Reiters bei
einem laufenden Schreiben, eine Meldung, die geht, wenn ihre Bedingung endet,
die Zeilen, die keinen Tipp annehmen, den Kopf des Reiters SERVO, kein Komma in
einer Zahl der deutschen Tabelle, ein Schreiben, das ein Link-Ausfall, ein
Neustart, **ABBRECHEN** und **STOP** abschneiden, eine Karte, die versagt, und
die Timeouts über den Überlauf der Uhr bei 2^32ms. `test_kst_panel_files` fährt
die Servodateien gegen ein Kartenmodell: jedes Ergebnis eines Namens, jede Art
von Datei, beide Servotypen und ihre Abweichung in beiden Richtungen, jede
Ablehnung, die Grenze von 5s, ein erstes Schreiben mit einer Karte, die voll ist
oder versagt. `test_kst_prog_cycle` prüft den Versorgungszyklus mit dem Port des
IOmcu und einem PD-mini-Modell, dessen Ausgang das Servomodell versorgt. Dieses
Servo tritt nur beim Einschalten in den Programmiermodus ein und wendet
geschriebene Werte erst beim nächsten Einschalten an. Die Fälle umfassen:
**VERBINDEN** mit eingeschaltetem Ausgang (aus, bei 999ms noch aus und kein
Sync, an bei 1000ms, der Sync 1000ms nach dem Einschalten), mit ausgeschaltetem
Ausgang und ohne PD mini; **ABBRECHEN**, **STOP**, ein Einschalten, ein Wechsel
des Ziels und ein Link-Ausfall in der Zeit aus; den Zyklus über den Überlauf der
Uhr bei 2^32ms; **VERLASSEN** nach einem Schreiben mit und ohne PD mini, ohne
Schreiben, mit **ABBRECHEN**, **STOP** und einem Link-Ausfall im Zyklus, an
einem IOmcu ohne LEAVE und für eine Sitzung, deren Beginn das Panel nicht sah;
das Warten nach diesem Zyklus bei 0, 1, 3000 und 10.000ms, mit **ABBRECHEN**,
**STOP** vor und nach einem **ABBRECHEN**, einem Link-Ausfall und dem
ausgeschalteten Ausgang darin, über den Überlauf bei 2^32ms und an einem IOmcu
vor Link-Version 4.30 mit und ohne Warten. `test_kst_panel_type` prüft die Zeile
TYP, die Typwahl vor dem Laden, das Abbrechen der Liste, das Speichern des
gewählten Typs und die Meldungen nach einem Schreiben sowie auf der Seite
VERLASSEN, jeweils mit und ohne PD mini. `test_kst_panel_limrun` prüft den
Endlagenlauf mit dem Servo hinter dem Ausgang des PD mini und ohne PD mini, wo
er nichts schreibt, und einen Lauf, dessen Verlassen der Lesesitzung nichts zu
den Sollwerten fragt. `test_servo_restore` prüft die Rückfrage auf SERVO nach
einem Verlassen, das den Ausgang eingeschaltet lässt: nach KST und Hitec, JA,
NEIN, JA über 6,0V über NUR HV-SERVOS, einen Port, der das Netzteil hält,
Tastenfeld und Frage von SERVO und das Halten von NETZTEIL EIN davor, ein
Ausschalten, das Ausschalten eines Fehlers, NETZTEIL AUS und einen STOP,
NETZTEIL AUS, während sie oder die HV-Warnung steht, Sollwerte, die nicht
abweichen, einen geänderten Sollwert, eine gesenkte Grenze und die gezeichnete
Frage in beiden Sprachen: NETZTEIL IST EINGESCHALTET in ihrem Rahmen, JA und NEIN
je gedrückt; keine Frage auf einer Platine, deren Ports aus ihrer eigenen
Versorgung laufen und auf der eine Sitzung den SUPPLY-Bildschirm nicht hält; und
keine Frage bei einem Ende des Haltens ohne Verlassen, bei einem Verlassen des
einen Programmierers unter dem Halten des anderen oder wenn die Ports unter
einer Sitzung auf ihre eigene Versorgung wechseln; und die Frage einmal beim
Ende der Angabe der Page SUPPLY nach einem Verlassen und nicht nach einem
anderen Ende. `test_kst_panel_leave` und `test_hitec_panel` fahren dasselbe
durchgehend: ein Verlassen bietet die Sollwerte zurück an; ein STOP, ein
verlorener Link, ein Neustart des IOmcu und PORT FREIGEBEN bieten nichts an; ein
Verlassen von KST fragt beim Ende der Angabe der Page SUPPLY, die das
Hitec-Overlay weitergibt. `test_kst_prog_cycle` und `test_hitec_prog_safe`
zählen die Verlassen, die in PWM enden (`kst_prog_leaves()`,
`hitec_prog_leaves()`), und keines der anderen Enden. `test_kst_file` fährt
Dateien im Format 1 und 2: die Typzeile, ihr Fehlen, eine Zeile im Format 1
gegen 20k_sel. `test_kst_panel_nocard` fährt die Schreiben ohne Karte: das erste
Schreiben, ein Zurückspielen und ein Lösen des Pairings, ein früh losgelassenes
Halten, eine zwischen zwei Schreiben eingehängte Karte und eine während des
Haltens zum Schreiben entnommene Karte, mit der erst das nächste Halten
schreibt; `test_kst_panel_frame` fährt dieses Halten im Reiter und in der
Fußzeile. Ein Kommando, das die Control-Task nach Ablauf seiner 2s annimmt,
erreicht keine Leitung, für jede Art von Vorgang; eine Ablehnung bei jedem
späteren Austausch jeder Art von Vorgang verlangt **ALLES AUSLESEN**; jeder
Ergebniscode der Sitzung hat eine Klasse, und ein Code ohne Klasse lässt den
Test fehlschlagen; ein Zurückspielen, das die Karte bei jedem Dateischritt nicht
starten lässt, lässt die offenen Werte stehen; die Sperre bei der Antwort auf
die Datei des Servos und auf den Vermerk, mit geschlossener Freigabe, dem Port
in PWM, einem anderen belegten Port, einem laufenden Vorgang am Port, einem noch
nicht gelesenen Status, den eingeschalteten Zustand vom IOmcu und vom
Bildschirm, STOP und ohne Änderung; einer, der vor der Antwort endet, lässt das
Schreiben gehen; ein Vermerk von einer Karte, die vor und nach dem Lesen
eingebunden wird, desselben und eines anderen Servos.
