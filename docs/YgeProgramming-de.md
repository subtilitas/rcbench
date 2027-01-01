# YGE-ESC-Programmierung

<sub>[English](YgeProgramming.md) · **Deutsch**</sub>

![Die Seite YGE-ESCs mit 3 Nummern: PORT J1-1, VERSORGUNG VON HAND, VERBINDEN](img/de/menu-yge.png)

Hier liest du die Einstellungen eines Motorreglers (ESC) von YGE aus und änderst
einzelne Werte, zum Beispiel die BEC-Spannung.

## Was du brauchst

- den YGE-Regler. Am Motor ist **kein Propeller**. Seine Betriebsart (Mode) ist schon
  eingestellt: Das Einstellen der Betriebsart ändert alle Werte, deshalb kommt es
  zuerst.
- seinen eigenen Akku. Er bleibt bis Schritt 4 ab.
- am besten eine SD-Speicherkarte im Panel. Darauf sichert die RCbench die alten
  Werte.

Das **Telemetriekabel** des Reglers kommt an den Programmierport (J1), von vorn gesehen
der rechte, Platz 1 ganz links. Nur Signal (oben) und Minus (unten) kommen an die
RCbench. Das Gaskabel steckst du ab.

## Eine Einstellung ändern

1. Öffne MOTOR & ESC, dann PROGRAMMIEREN, dann `YGE-ESCs`.
2. Bei PORT steht J1-1. Tippe bei VERSORGUNG auf das Feld und wähle VON HAND. YGE
   erlaubt für den Regler nur Akkus.
3. Halte VERBINDEN 2 Sekunden.
4. Sagt das Panel es an, stecke den Akku an und tippe auf VERSORGUNG EIN. Dafür hast
   du 60 Sekunden.
5. Wähle oben einen Reiter, tippe auf einen Wert und ändere ihn. Noch ist im Regler
   nichts geändert.
6. Halte 1 WERTE SCHREIBEN 2 Sekunden. Die Zahl zählt deine Änderungen. Die RCbench sichert die alten Werte, schreibt und
   liest zur Kontrolle noch einmal.
7. Tippe auf VERLASSEN.
8. Ziehe den Akku ab.

**Klappt es nicht?** [VERBINDEN endet mit einer
Zeile](Problems-de.md#verbinden-auf-der-yge-seite-endet-mit-einer-zeile-zum-port).

## Extras

- **DATEIEN:** eine Sicherung zurückholen.
- **NEU AUSLESEN:** die Werte noch einmal aus dem Regler holen.
- **BOOT-WARTEZEIT:** wie lange die RCbench auf den Start des Reglers wartet.

## Genauer

Die Zeile trägt rechts `OPENYGE`. Ihre Sitzung liest und schreibt die Parametertabelle des Reglers auf dem Pin eines Programmier-Ports. Die Zeile bleibt gedimmt, bis der IOmcu `LINK_CAP_YGE` (Bit 9) meldet. Die Link-Seiten beschreibt [Programmierung für YGE-ESCs](LinkYge-de.md), Leitung und Tabelle [OpenYGE](OpenYGE-de.md).

YGE ist ein Name oder eine Marke seines Inhabers. Er steht hier nur, um zu sagen, mit welchen ESCs dies arbeitet.

## Aktuelle Einschränkungen

- VERSORGUNG wird nur im RAM gehalten. Nach einem Neustart des Panels steht sie auf GESCHALTET.
- Ein Stopp, ein Fehler oder ein Linkverlust zwischen dem ersten Frame eines Schreibvorgangs und dem Ende seines Nachlesens lässt die Tabelle des ESC bis zum nächsten Lesen unbekannt.
- Die Bedeutung der Indizes 16, 19 und 28 bis 31 ist nicht bekannt. RAW zeigt sie als Zahlen; sie werden nie geschrieben.
- POLE PAIRS (Index 20) ist nur lesbar: Ob der ESC Paare oder Pole zählt, ist nicht bekannt.

## Was es braucht

| Punkt | Wert |
|---|---|
| Leitung | Telemetriesignal und Masse des ESC am Pin eines Programmier-Ports; das Gaskabel abgezogen |
| Firmware schreibbar | ab V1.03547, eine Tabelle mit 32 Parametern, Protokoll-Header ab Version 3 |
| Firmware lesbar | jede, die antwortet; eine nicht schreibbare Tabelle zeigt `NUR LESEN` mit dem Grund |
| Versorgung | GESCHALTET: der PD mini mit SPANNUNG und STROMBEGRENZUNG. VON HAND: der eigene Akku des ESC |
| Karte | FAT32 oder exFAT für das Backup und DATEIEN; ein Schreiben ohne Karte hält die alten Werte nur im RAM |

Führe vor der ersten Sitzung die Mode-Einstellung aus (MOTOR & ESC > PROGRAMMIEREN > `ESCs per Gasknüppel`). Sie setzt alle Werte; diese Sitzung ändert danach einzelne Werte.

## Verbinden

Der Streifen auf jeder Seite nennt das Ziel, zum Beispiel
`ZIEL GPIO 13 PROG-PORT 1`, am rbmod-Carrier `ZIEL J1-1 PROG-PORT`, danach das
Netzteil und MOTOR AUS oder MOTOR EIN. Mit `VON HAND` zeigt das Netzteil
`VON HAND`. Ein Port mit unbekanntem Pin zeigt `PROG-PORT 1` in der Warnfarbe.

| Zeile | Bereich | Vorgabe |
|---|---|---|
| PORT | Programmier-Ports 1 bis 4, dann die Ports des Servo Moduls mit einem Programmierport (`MODUL S1` bis `MODUL S9`) | der erste der Liste, J1-1 auf dem rbmod-Carrier |
| VERSORGUNG | GESCHALTET, VON HAND | GESCHALTET |
| SPANNUNG | 3.00V, oder die untere Grenze von SUPPLY, wenn höher, bis zur oberen Grenze von SUPPLY für dieses Board, höchstens 20.00V | Sollwert von SUPPLY |
| STROMBEGRENZUNG | 0.05A, oder die untere Grenze von SUPPLY, wenn höher, bis zur oberen Grenze von SUPPLY, höchstens 3.00A | Sollwert von SUPPLY |
| BOOT-WARTEZEIT | 1.0s bis 20.0s | 5.0s |

SPANNUNG und STROMBEGRENZUNG folgen SUPPLY, bis ein Wert eingetippt wird. Mit `VON HAND` gilt keiner von beiden; beide sind gedimmt. Ändert sich ein Wert, während VERBINDEN gehalten wird, endet das Halten.

Nimm den Propeller ab. Schließe nur Telemetriesignal und Masse an. Die mittlere Ader des Gaskabels (BEC, Battery Eliminator Circuit) bleibt vom Prüfstand getrennt. YGE erlaubt nur Akkus als Versorgung des ESC; `VON HAND` nutzt den eigenen Akku des ESC.

`2s HALTEN: VERBINDEN` ist ein 2s-Halten, grün mit Übergang zu Rot. Loslassen bei 1999ms sendet nichts. Bei 2000ms sendet das Panel OPEN, dann ENTER mit dem Schlüssel, dann READ. `VON HAND` hält bei `WARTE AUF VERSORGUNG`: Schließe den Akku an und tippe innerhalb von 60s `VERSORGUNG EIN`.

![Verbindungsseite](img/de/motor-yge-connect.png)

![Port-Liste](img/de/motor-yge-port.png)

![Verbindungsseite, VON HAND](img/de/motor-yge-hand.png)

![Tastenfeld der Boot-Wartezeit](img/de/motor-yge-boot.png)

![Eintritt](img/de/motor-yge-entering.png)

![Warten auf Versorgung](img/de/motor-yge-handwait.png)

![Halten auf VERBINDEN bei 1s von 2s](img/de/motor-yge-fill-connect.png)

### An einem Port des Servo Moduls

Ein Eintrag `MODUL S<k>` führt die Sitzung am IOmcu des Servo Moduls durch den
Seitentunnel ([Servo
Modul](Nodes-servo-de.md#esc-programmierung-an-den-ports-des-moduls)). Die Zeile
zeigt `MODUL S3`, in der Warnfarbe, solange CONNECT dort abgewiesen wird.
CONNECT ist dann grau, und ein Druck nennt den Grund, zum Beispiel
`MODUL S3: DAS MODULSIGNAL IST EIN. SCHALTE ES ERST AUS`. Gründe: kein Tunnel
zum Modul, der IOmcu des Moduls in 2500ms nicht gelesen, eine andere Platine als
4, kein Programmierport auf dem Pin, ein BEC am Port, der STOP, SERVO oder MOTOR
EIN, das Modulsignal EIN, ein anderer Programmierer an einem Modulport. An einem
Modulport nimmt SPANNUNG 0.80V bis 8.40V, den Bereich des Sollwerts der Schiene,
und STROMBEGRENZUNG 0.05A bis 3.00A ohne Strombegrenzung des Panels; die Grenzen
von SUPPLY gelten nur für die eigenen Ports des Panels. Nicht eingegebene Werte
für VOLTAGE und CURRENT LIMIT folgen auf einem Modul-Port nicht dem Sollwert des
Bildschirms SUPPLY: sie behalten ihre Werte, gehalten in diesen Bereichen.
GESCHALTET nimmt die Versorgung aus der Schiene des Moduls: eine andere Spannung
als der Sollwert der Schiene wird abgewiesen, solange ein anderer Modulport an
ist
(`YGE MIT 7.40V SCHALTET S1, S9 AUS. SCHALTE SIE ERST AUS, ODER NIMM VON HAND`).
Ein Tunnelfehler in einer Sitzung ist ein Fehler: jeder Ausgang geht an beiden
IOmcus aus.

## Die Tabs

| Tab | Zeilen |
|---|---|
| IDENTITÄT | ESC-Typ mit Namen, Firmware, Seriennummer, Parameterzahl, `SCHREIBBAR` oder `NUR LESEN` mit dem Grund |
| MODE & BEC | ESC MODE, BEC VOLTAGE, BEC UP TO 12V, DIRECTION, F3C AUTOROTATION, KEEP MAH |
| SCHUTZ | CUT-OFF HANDLING, CUT-OFF VOLTAGE, CURRENT LIMIT |
| START | START POWER MIN, START POWER MAX, MOTOR TIMING, THROTTLE RESPONSE, ACTIVE FREEWHEEL, STARTUP RESPONSE |
| GOVERNOR & RPM | GOV P GAIN, GOV I GAIN, PINION TEETH, MAIN GEAR TEETH, POLE PAIRS |
| STICK | STICK ZERO, STICK RANGE |
| RAW | Indizes 16 und 19, TELEMETRY TYPE, FLAGS als `0x0000`, Indizes 28 bis 31 |

DIRECTION, F3C AUTOROTATION, KEEP MAH und BEC UP TO 12V sind Bits von Index 26 (FLAGS) und haben eigene Zeilen. Eine Zeile, deren Index die Parameterzahl der Tabelle erreicht oder übersteigt, entfällt.

Ein CHECK-Feld (ESC MODE, BEC VOLTAGE, CUT-OFF HANDLING, DIRECTION, CURRENT LIMIT) hat seinen Namen in der Warnfarbe. Eine nur lesbare Zeile ist gedimmt und öffnet nichts. Mikrosekunden erscheinen als `us`: Die Schrift des Panels hat kein µ.

Ein Tipp auf eine Auswahl öffnet eine Liste der Werte, mit denen das Feld geschrieben werden darf. Ein Tipp auf eine Zahl öffnet das Tastenfeld; ein Wert außerhalb der schreibbaren Menge wird abgelehnt, und das Tastenfeld bleibt offen. BEC VOLTAGE nimmt 5.5V bis 8.4V, solange BEC UP TO 12V aus ist. Eine Änderung ändert einen Entwurf auf dem Panel und markiert die Zeile mit `*`. Bis WRITE geht nichts zum ESC. Ein Wert, der auf den gelesenen zurückgesetzt wird, ist keine Änderung.

Ein geändertes CHECK-Feld steht über der Fußleiste mit seinem neuen Wert, zum Beispiel `PRÜFE BEC VOLTAGE 8.0V`; mehr als eines ergänzt `+1 WEITERE`.

![Identität](img/de/motor-yge-id.png)

![Mode und BEC](img/de/motor-yge-mode.png)

![Schutz](img/de/motor-yge-protect.png)

![Start](img/de/motor-yge-start.png)

![Governor und Drehzahl](img/de/motor-yge-gov.png)

![Stick](img/de/motor-yge-stick.png)

![Raw](img/de/motor-yge-raw.png)

![Auswahlliste](img/de/motor-yge-choice.png)

![Zahlen-Tastenfeld](img/de/motor-yge-number.png)

![Nur lesbare Tabelle](img/de/motor-yge-readonly.png)

## Schreiben

Die Fußleiste trägt `NEU AUSLESEN`, `DATEIEN`, `n WERTE SCHREIBEN` und `VERLASSEN`. `n WERTE SCHREIBEN` zählt die geänderten Indizes; die vier Bits von Index 26 zählen als 1. Ohne Änderung oder während eine Anfrage läuft ist es grau, und ein Druck darauf tut nichts. Eine nicht schreibbare Tabelle hat kein WRITE.

`n WERTE SCHREIBEN` ist ein 2s-Halten, grün mit Übergang zu Bernstein, ohne Bestätigungsseite. Loslassen bei 1999ms sendet nichts. Bei 2000ms speichert das erste Schreiben der Sitzung zuerst das Backup `BENCH/YGE/CONF/YGE001-<Typ>.TXT`, zum Beispiel `YGE001-5712` für Typcode 5712, und sendet das WRITE, wenn die Karte geantwortet hat. Ohne Karte, mit einer Karte, die weder FAT32 noch exFAT ist, oder wenn das Speichern scheitert, geht das WRITE, und die alten Werte bleiben nur im RAM; die Meldung sagt es. Antwortet die Karte 10s nicht, geht kein WRITE. Spätere Schreibvorgänge derselben Sitzung speichern kein Backup.

Der IOmcu liest die Tabelle vor dem Schreiben erneut und lehnt es ohne gesendeten Frame ab, wenn sie von dem Lesen abweicht, aus dem der Entwurf stammt. Nach dem Schreiben liest er die ganze Tabelle zurück und vergleicht sie mit dem Entwurf: `Geschrieben und erneut ausgelesen.`

`NEU AUSLESEN` liest ohne Änderungen sofort. Mit ungeschriebenen Änderungen öffnet es eine Seite, die sie auflistet; `2s HALTEN ZUM AUSLESEN` liest, `ABBRECHEN` behält den Entwurf.

![Änderungen mit der PRÜFE-Zeile](img/de/motor-yge-check.png)

![Halten auf SCHREIBEN bei 1s von 2s](img/de/motor-yge-fill-write.png)

![Warten auf die Karte](img/de/motor-yge-card.png)

![Schreiben](img/de/motor-yge-writing.png)

## Dateien

`DATEIEN` listet `YGE001` bis `YGE999` aus `BENCH/YGE/CONF`, die neueste zuerst. Ein Tipp auf eine Datei lädt ihre Werte in den Entwurf und nennt ihre Zahl: `2 Werte aus der Datei in den Entwurf geladen. SCHREIBEN sendet sie.` Eine Datei eines anderen ESC-Typs oder mit einem Wert außerhalb der schreibbaren Menge wird mit dem Grund abgelehnt; der Entwurf bleibt. Ein Ordner ohne Datei meldet `Keine YGE-Dateien in BENCH/YGE/CONF.`

![Dateiliste](img/de/motor-yge-files.png)

## Verlassen

`VERLASSEN` ohne Änderungen ist ein Tipp: LEAVE, wenn der ESC antwortet, dann CLOSE. Der Pin geht an seinen Port zurück, und der PD mini geht aus. Mit ungeschriebenen Änderungen öffnen `VERLASSEN` und `ZURÜCK` eine Seite, die jede Änderung als `BEC VOLTAGE: 7.4V -> 8.0V` auflistet. `2s HALTEN: OHNE SCHREIBEN VERLASSEN` verlässt, `BLEIBEN` behält den Entwurf. Mit `VON HAND` trennst du den Akku des ESC selbst.

![Seite Verlassen](img/de/motor-yge-leave.png)

![Halten auf VERLASSEN bei 1s von 2s](img/de/motor-yge-fill-leave.png)

## Stopps und andere Schreiber

`ABBRECHEN` wirkt beim Drücken, auch mit einem anderen Finger auf dem Display. STOP, eine Stoppflanke, ein Fehler, ein verlorener Heartbeat oder ein 200ms stiller Link parken die Leitung und schalten den PD mini und PROG_SUPPLY sofort ab, auch während eines Schreibvorgangs; jeder Ausgang geht aus. Ein von der Seite gesetzter Stopp bietet `STOP LÖSEN` und `PIN ZURÜCK`; der eigene Stopp des Panels bietet nur `PIN ZURÜCK`. Nach `STOP LÖSEN` bleibt der Pin ohne Sitzung gehalten: `PIN ZURÜCK` gibt ihn zurück. Ein verlorener Link schließt jede Liste, jedes Tastenfeld und jede Seite.

Ein Pin, den ein anderer Schreiber hält, etwa `yge` der Prüfstandskonsole, zeigt
seinen Port; `PIN FREIGEBEN` öffnet eine Seite, und `2s HALTEN ZUM FREIGEBEN`
schließt diese Sitzung. Ein Port, der seinen Pin nicht zurückgenommen hat, zeigt
`PIN NICHT AN AUSGANG ZURÜCKGEGEBEN`: SERVO und MOTOR gehen nicht an, bis ein
CLOSE ihn zurückgibt. `PIN NOCHMALS` sendet dieses CLOSE.

![Gestoppt](img/de/motor-yge-stopped.png)

![Pin gehalten](img/de/motor-yge-held.png)

![Pin eines anderen Schreibers](img/de/motor-yge-other.png)

![Pin nicht zurück](img/de/motor-yge-not-back.png)
