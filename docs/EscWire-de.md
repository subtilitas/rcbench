# ESC-Signalleitung

<sub>[English](EscWire.md) · **Deutsch**</sub>

![Die Seite ESC-SIGNALLEITUNG mit 3 Nummern: ZIEL J2-2, VERSORGUNG VON HAND, VERBINDEN](img/de/menu-esc-wire.png)

Hier liest du die Einstellungen eines Motorreglers (ESC) aus und änderst sie am
Panel, zum Beispiel die Drehrichtung oder die Bremse. Es geht mit Reglern, auf denen
AM32, Bluejay, BLHeli_S oder ESCape32 läuft.

## Was du brauchst

- den Motorregler. Am Motor ist **kein Propeller**.
- seinen Akku. Er bleibt bis Schritt 4 ab.
- am besten eine SD-Speicherkarte im Panel. Darauf sichert die RCbench die alten
  Werte.

Angesteckt wird wie [beim Motortest](FirstMotor-de.md#anschließen): am Servo-Port (J2),
Platz 2, nur Signal und Minus. Die mittlere Ader bleibt frei und isoliert. Der Platz
ist auf OUTPUTS als MOTOR PWM angemeldet. Servos ziehst du ab.

## Eine Einstellung ändern

1. Öffne MOTOR & ESC, dann PROGRAMMIEREN, dann die Zeile `AM32, Bluejay, BLHeli_S,
   ESCape32`.
2. Bei ZIEL steht J2-2. Tippe bei VERSORGUNG auf das Feld und wähle VON HAND. Das
   heißt: Der Regler bekommt seine Spannung aus seinem Akku.
3. Halte VERBINDEN 2 Sekunden. Der Akku ist noch ab, denn der Regler hört nur kurz nach
   dem Anstecken zu.
4. Sagt das Panel es an, stecke den Akku an und tippe auf VERSORGUNG EIN. Dafür hast
   du 60 Sekunden.
5. Die Einstellungen erscheinen. Tippe auf einen Wert und ändere ihn. Noch ist im
   Regler nichts geändert.
6. Tippe auf 1 WERTE SCHREIBEN. Die Zahl zählt deine Änderungen. Lies die Liste, dann
   halte 2s HALTEN ZUM SCHREIBEN. Lass den Akku dabei stecken.
7. Steht dort, dass geschrieben ist, tippe auf ZURÜCK und halte
   2s HALTEN ZUM VERLASSEN.
8. Ziehe den Akku ab.

**Klappt es nicht?** Kommt keine Antwort, hat der Regler oft eine andere Software:
[Die Seite liest keinen
ESC](Problems-de.md#die-seite-esc-signalleitung-liest-keinen-esc-oder-liest-einen-den-sie-nicht-schreibt).

## Extras

- **DATEIEN:** eine Sicherung zurückholen oder einen zweiten Regler genauso
  einstellen.
- **NEU AUSLESEN:** die Werte noch einmal aus dem Regler holen.
- **VERSORGUNG GESCHALTET:** Die RCbench versorgt den Regler über die XT60-Buchse
  selbst und schaltet ihn im richtigen Moment ein. Dann ist kein Akku am Regler. An
  der mittleren Reihe von J2 liegt dabei dieselbe Spannung.

## Genauer

Die Zeile trägt rechts die Bezeichnung `SIGNALLEITUNG`. Ihre Sitzung nutzt einen Gas-Slot oder einen DShot-Port. Die Zeile bleibt abgeblendet, bis der IOmcu `LINK_CAP_PROGRAM` meldet. Die Datenformate beschreibt [Die ESC-Einstellungsseiten](LinkEsc-de.md).

Dieser Code entstand aus einer Verhaltensspezifikation, ohne Zugriff auf die Firmware-Quellen.

## Aktuelle Einschränkungen

- Nach `TORN` oder `LOST` gehen alle Ausgänge aus. Bei BLHeli_S und Bluejay verliert die Einstellungsseite dann ihre 48 Tag-Bytes und lässt sich nur noch auslesen. Ein AM32 bleibt gelöscht, bis du BACKUP ZURÜCKSPIELEN ausführst.
- 10 fehlgeschlagene Leseversuche der Seite stoppen die Sitzung. Das entspricht beim Poll-Takt 50ms. Dies gilt auch während eines Schreibvorgangs: Er endet mit `NO_ANSWER`, einem Fehler und STOP.
- Der Vermerk `ESCW.TXT` wird vor dem Schreiben gespeichert. Er bleibt auf der Karte, auch wenn der Schreibvorgang danach abgebrochen wird. Sein Ergebnis geht aus dem Vermerk nicht hervor.
- SimonK wird nicht unterstützt: Der Prüfstand hat dafür keine Implementierung über die Signalleitung, und keine Seite bietet es an. Ein ESC mit SimonK meldet `Keine Antwort`.

## Was es nimmt

| Firmware | Geschrieben | Nur lesen, mit Feldnamen | Editierbare Felder |
|---|---|---|---:|
| BLHeli_S | Layout 33 | Layout 32 | 12 |
| Bluejay | Layout 208 | Layouts 33, 200 bis 207 | 15 |
| AM32 | Revisionen 3 und 4 | | 39 auf Revision 3, 40 auf Revision 4 |
| ESCape32 | Revision 17 | | 46 |

Eine Seite ohne Feldnamen zeigt ihre Bytes, 16 je Zeile. Bei einer Firmware oder einem Layout ohne Schreibunterstützung fehlt die Taste zum Schreiben.

## Drücken und Halten

Eine Taste bleibt vom Drücken bis zum Loslassen in der gedrückten Farbe. Dabei wird nur diese Taste neu gezeichnet. Beim Halten füllt sie sich innerhalb von 2s zu Rot, in beiden Framebuffern: VERBINDEN und NEUSTART von Grün, das Halten einer Frage von seiner dunklen Farbe, beim Schreiben und Zurückspielen zu Cyan. VERBINDEN und NEUSTART sind grau, solange sie abgelehnt würden, und ein Druck nennt den Grund. ABBRECHEN wirkt sofort beim Drücken.

![Hold auf VERBINDEN bei 1s von 2s](img/de/motor-wire-fill-connect.png)

![Hold auf NEUSTART bei 1s von 2s](img/de/motor-wire-fill-again.png)

![Hold auf SCHREIBEN bei 1s von 2s](img/de/motor-wire-fill-write.png)

![Hold auf ohne Backup schreiben bei 1s von 2s](img/de/motor-wire-fill-no-backup.png)

![Hold auf VERLASSEN bei 1s von 2s](img/de/motor-wire-fill-leave.png)

![Hold auf FREIGEBEN bei 1s von 2s](img/de/motor-wire-fill-release.png)

![Hold auf ZURÜCKSPIELEN bei 1s von 2s](img/de/motor-wire-fill-restore.png)

![NEU AUSLESEN gedrückt](img/de/motor-wire-press-read.png)

![VERSORGUNG EIN gedrückt](img/de/motor-wire-press-hand.png)

![ZURÜCK gedrückt](img/de/motor-wire-press-back.png)

![eine Zeile gedrückt](img/de/motor-wire-press-row.png)

![ABBRECHEN gedrückt](img/de/motor-wire-press-cancel.png)

![WEITER gedrückt](img/de/motor-wire-press-next.png)

![ZURÜCK der langen Liste gedrückt](img/de/motor-wire-press-prev.png)

![ein Listeneintrag gedrückt](img/de/motor-wire-press-choice.png)

![ABBRECHEN einer Liste gedrückt](img/de/motor-wire-press-list-cancel.png)

## Verbinden

Der Streifen zeigt das Ziel der Sitzung, zum Beispiel `ZIEL GPIO 0 SLOT 1`, am
rbmod-Carrier `ZIEL J2-3`, gefolgt vom Netzteil und MOTOR AUS oder MOTOR EIN.
Fehlt ein Ziel-Pin, erscheint die Zielangabe in der Warnfarbe.

| Zeile | Bereich | Vorgabe |
|---|---|---|
| ZIEL | Gas-Slots und DShot-Ports, dann die Ports des Servo Moduls mit einem ESC-Ziel (`MODUL S1` bis `MODUL S9`) | der erste der Liste; auf dem rbmod-Carrier die niedrigste J2-Position mit Gas, sonst die niedrigste J1-Position mit DShot. Ein gewähltes Ziel bleibt bei seinem Pin, auch über einen Verbindungsausfall. Solange sein Ausgang kein Gas-Ausgang ist, steht in der Zeile `ZIEL WÄHLEN`, und VERBINDEN wird abgelehnt |
| VERSORGUNG | GESCHALTET, VON HAND | GESCHALTET |
| SPANNUNG | 3,00V, oder die untere Grenze von SUPPLY, falls höher, bis zur oberen Grenze von SUPPLY für diese Platine und diese Einstellung | Sollwert von SUPPLY |
| STROMBEGRENZUNG | 0,05A, oder die untere Grenze von SUPPLY, falls höher, bis zur oberen Grenze von SUPPLY für diese Platine und diese Einstellung | Sollwert von SUPPLY |
| EINSTIEGSZEIT | 0,5s bis 120s | 3,0s |
| AUS-ZEIT | 0s bis 10s | 1,0s |

Die Sitzung hat keine Vorgabespannung. SPANNUNG und STROMBEGRENZUNG folgen SUPPLY, bis du auf eine Zahl tippst und einen anderen Wert eingibst. VERSORGUNG behält die letzte Wahl auch nach einem Neustart des Panels im nichtflüchtigen Speicher (NVS-Schlüssel `escw_by_hand`). Ohne gespeicherten Wert beginnt sie mit GESCHALTET. GESCHALTET nutzt den PD mini. VON HAND legt die Leitung auf high und wartet höchstens 60s auf `VERSORGUNG EIN`.

Nimm den Propeller ab. Schließe nur Signal und Masse an: Ein BEC (Battery Eliminator Circuit) auf der Mittelader des ESC würde sonst die Versorgungsschiene des Prüfstands speisen. Stecke Servos ab. VERBINDEN ist ein 2s-Halten, von Grün zu Rot.

![Verbinden](img/de/motor-wire-connect.png)

![Verbinden, VON HAND](img/de/motor-wire-hand.png)

![Tastenfeld Spannung](img/de/motor-wire-keypad.png)

![Zielliste](img/de/motor-wire-target.png)

![Kein Ziel](img/de/motor-wire-notarget.png)

![Eintritt](img/de/motor-wire-entering.png)

![Wartet auf Strom](img/de/motor-wire-handwait.png)

### An einem Port des Servo Moduls

Ein Eintrag `MODUL S<k>` führt die Sitzung am IOmcu des Servo Moduls durch den
Seitentunnel ([Servo
Modul](Nodes-servo-de.md#esc-programmierung-an-den-ports-des-moduls)). Die Zeile
zeigt `MODUL S3`, in der Warnfarbe, solange VERBINDEN dort abgewiesen wird.
CONNECT ist dann grau, und ein Druck nennt den Grund, zum Beispiel
`MODUL S3: DAS MODULSIGNAL IST EIN. SCHALTE ES ERST AUS`. Gründe: kein Tunnel
zum Modul, der IOmcu des Moduls in 2500ms nicht gelesen, eine andere Platine als
4, kein ESC-Ziel auf dem Pin, ein BEC am Port, der STOP, SERVO oder MOTOR EIN,
das Modulsignal EIN, ein anderer Programmierer an einem Modulport. An einem
Modulport nimmt SPANNUNG 0.80V bis 8.40V, den Bereich des Sollwerts der Schiene,
und STROMBEGRENZUNG 0.05A bis 3.00A ohne Strombegrenzung des Panels; die Grenzen
von SUPPLY gelten nur für die eigenen Ports des Panels. Nicht eingegebene Werte
für VOLTAGE und CURRENT LIMIT folgen auf einem Modul-Port nicht dem Sollwert des
Bildschirms SUPPLY: sie behalten ihre Werte, gehalten in diesen Bereichen.
GESCHALTET nimmt die Versorgung aus der Schiene des Moduls: eine andere Spannung
als der Sollwert der Schiene wird abgewiesen, solange ein anderer Modulport an
ist
(`ESC MIT 7.40V SCHALTET S1, S9 AUS. SCHALTE SIE ERST AUS, ODER NIMM VON HAND`).
Ein Tunnelfehler in einer Sitzung ist ein Fehler: jeder Ausgang geht an beiden
IOmcus aus.

## Die Einstellungen

IDENTITÄT zeigt Firmware, Version, Layout oder Revision, Signatur oder Name sowie `SCHREIBBAR` oder `NUR LESEN` mit Begründung. Die anderen Reiter enthalten die Einstellungsfelder. Tippe auf eine Zahl, um das Tastenfeld zu öffnen, oder auf eine Auswahl, um ihre Liste zu öffnen. Jeder Editor zeigt die Hilfezeile des Felds. Änderungen betreffen zunächst nur den Entwurf auf dem Panel; geänderte Felder sind am Namen markiert. Erst SCHREIBEN überträgt sie zum ESC.

NEU AUSLESEN liest die Einstellungen aus dem ESC und ersetzt den Entwurf damit. Ohne Änderung im Entwurf liest ein Tippen sofort. Mit 1 oder mehr nicht geschriebenen Änderungen öffnet das Tippen eine Seite mit `Nicht geschriebene Änderungen gehen verloren.`; ein 2s Halten, das zu Rot blendet, liest aus, ABBRECHEN behält den Entwurf.

![AM32 Identität](img/de/motor-wire-am.png)

![AM32 Motor](img/de/motor-wire-am-motor.png)

![AM32 Bremse und Sinus](img/de/motor-wire-am-brake.png)

![AM32 Eingang](img/de/motor-wire-am-input.png)

![AM32 Schutz](img/de/motor-wire-am-protect.png)

![Eine Auswahl](img/de/motor-wire-am-choice.png)

![Eine Zahl](img/de/motor-wire-am-number.png)

![BLHeli_S](img/de/motor-wire-s.png)

![Bluejay](img/de/motor-wire-bj.png)

![BLHeli_S Identität](img/de/motor-wire-s-id.png)

![BLHeli_S Eingang und Ton](img/de/motor-wire-s-2.png)

![Bluejay Identität](img/de/motor-wire-bj-id.png)

![Bluejay Eingang und Ton](img/de/motor-wire-bj-2.png)

![ESCape32 Identität](img/de/motor-wire-e32.png)

![ESCape32 Motor](img/de/motor-wire-e32-1.png)

![ESCape32 Duty](img/de/motor-wire-e32-2.png)

![ESCape32 Gas](img/de/motor-wire-e32-3.png)

![ESCape32 Eingang und Ton](img/de/motor-wire-e32-4.png)

![ESCape32 Schutz](img/de/motor-wire-e32-5.png)

![Nur lesen, Identität](img/de/motor-wire-readonly.png)

![Nur lesen, Zeilen](img/de/motor-wire-readonly-rows.png)

![Bytes eines Layouts ohne Feldnamen](img/de/motor-wire-hex.png)

## Schreiben

n WERTE SCHREIBEN öffnet eine Liste der Änderungen. Sicherheitskritische Felder bleiben editierbar. Sie stehen zuerst, mit `PRÜFE` in der Warnfarbe und ihrem neuen Wert. Jede Seite listet 12 Änderungen. Mit ZURÜCK und WEITER blätterst du durch die Liste. Die Taste zum Bestätigen durch 2s Halten, die dabei zu Cyan blendet, erscheint, nachdem du die letzte Seite gesehen hast. ESCape32 erlaubt bis zu 46 Änderungen auf 4 Seiten.

Die Bestätigungsseite hält eine eigene Kopie des Entwurfs. Durch Halten bestätigst du daher genau die aufgelisteten Änderungen. Bis zum Ergebnis des Schreibens nimmt die Sitzung dann nur ABBRECHEN und STOP an. ABBRECHEN während eines Kartenzugriffs bricht den Schreibvorgang ab; der ESC bleibt unverändert. SCHREIBEN wartet, solange eine Datei von der Karte gelesen wird. Trifft die Datei bei offener Bestätigungsseite ein, wird sie nicht geladen. Die Seite meldet dies.

1. Der erste Schreibvorgang einer Sitzung speichert ihr Backup unter `BENCH/ESCW/CONF`, als `ESCW001-AM32.TXT` bis `ESCW999-AM32.TXT` (siehe [Namen der Backups](#namen-der-backups)). Fehlt die Karte oder schlägt das Speichern fehl, fragt die Seite nach einer Bestätigung. Durch erneutes Halten für 2s setzt du den Vorgang ohne Backup fort. Das Halten gilt nur für diesen Schreibvorgang: Der nächste Schreibvorgang der Sitzung speichert zuerst das Backup und fragt erneut, wenn die Karte wieder ablehnt.
2. Der Vermerk `BENCH/ESCW/CONF/ESCW.TXT` enthält die geänderten Felder und die aus dem ESC ausgelesenen Einstellungen. Schlägt dieses Speichern fehl, fragt die Seite nach derselben Bestätigung. Jeder Schreibvorgang speichert seinen eigenen Vermerk; das Halten von 2s HALTEN: OHNE BACKUP lässt einen Schreibvorgang ohne ihn zu.
3. Die Sitzung liest erneut aus, schreibt, liest zurück und meldet das Ergebnis in Worten. Ein Schreibvorgang auf BLHeli_S oder Bluejay dauert etwa 3848ms.

Eine gelöschte Einstellungsseite kann nicht als Backup dienen. Die Sitzung verwendet die ersten ausgelesenen, nicht gelöschten Einstellungen. Nach dem Zurückspielen eines Backups sind dies die anschließend ausgelesenen Werte. Enthält eine `music`-Zeile ein Byte außerhalb 0x20 bis 0x7E, wird keine Datei erstellt. Die Sitzung schreibt nichts und nennt den Grund.

![Schreiben](img/de/motor-wire-am-write.png)

![Erste Seite einer langen Liste](img/de/motor-wire-am-long.png)

![Letzte Seite einer langen Liste](img/de/motor-wire-am-last.png)

![Die Karte nimmt das Backup](img/de/motor-wire-am-card.png)

![Kein Backup auf der Karte](img/de/motor-wire-no-backup.png)

![Dateien auf der Karte](img/de/motor-wire-files.png)

![Schreibt](img/de/motor-wire-am-running.png)

DATEIEN zeigt die Dateien auf der Karte, die neueste zuerst. Unter BACKUP DER SITZUNG SPEICHERN und DATEI LÖSCHEN stehen 11 Dateien je Seite. Hier kannst du das Backup der Sitzung auch von Hand speichern. Das Laden einer Datei ändert nur die editierbaren Felder des Entwurfs und setzt dieselbe Firmware und dasselbe Layout voraus. Eine im Editor des Panels geänderte Datei hat `edited` als letzte Zeile statt der Prüfsumme; die ESC-Programmierung liest ihre Feldzeilen.

### Namen der Backups

Der Name eines Backups ist `ESCW`, eine Nummer von 001 bis 999 und die Firmware: `ESCW001-AM32.TXT`, `ESCW002-BLHELI_S.TXT`, `ESCW003-BLUEJAY.TXT`, `ESCW004-ESCAPE32.TXT`. Ein von Hand gespeichertes Backup verwendet dasselbe Namensschema. Seine Nummer liegt um eins über der höchsten im Ordner, unabhängig vom Firmware-Zusatz im Dateinamen. So wird keine Nummer zweimal vergeben, und die neueste Datei steht zuerst. Ist die Nummer 999 belegt, nimmt die Sitzung die niedrigste freie Nummer; sind alle 999 belegt, sagt das Speichern, dass die Karte voll ist. Dateien mit Namen wie `ESCW001.TXT` und unter anderen Namen hineinkopierte Dateien werden genauso gelistet und geladen. `ESCW.TXT` ist der Vermerk zum Schreibvorgang, kein Backup.

### Eine Datei löschen

DATEI LÖSCHEN schaltet die Liste in den Löschmodus. Ein Tipp auf eine Datei öffnet die Bestätigung mit ihrem Namen. Halte die Taste 2s, um sie zu löschen; sie blendet dabei zu Rot. Anschließend wird die Liste erneut von der Karte gelesen. Backups, die diese Sitzung seit VERBINDEN gespeichert hat, lassen sich hier nicht löschen; die Seite erklärt dies. Verwende dafür LOGS > FILES. Schlägt das Löschen fehl, bleibt die Datei unverändert, und die Seite meldet den Fehler. Gelöscht wird nur auf der Karte, von der die Liste stammt. Hast du sie inzwischen gewechselt, wird nichts gelöscht, und die Seite nennt den Grund.

### Ablehnungscodes

Eine Datei, die nicht geladen wird, und ein Zurückspielen, das nicht startet, nennen den Grund in der Meldungszeile, mit einem Code und bei einer Datei mit der Zeile der Ablehnung:

```
Zeile 4: keine Einstellung hat diesen Namen. Wähle eine andere (Code 15).
Nicht zurückgespielt: die Datei gehört zu einem anderen ESC. Wähle seine eigene. (Code 10)
```

Eine abgelehnte Datei ändert nichts am Entwurf. Ein abgelehntes Zurückspielen sendet nichts an den ESC. Die Zeilennummer zählt ab 1; eine Ablehnung, die zu keiner Zeile gehört, hat keine.

Datei-Codes, aus `ew_file_err_t` (`protocols/escwire/include/ew_file.h`):

| Code | Grund |
| --- | --- |
| 1 | es wurde kein Dateitext übergeben |
| 2 | die Datei ist größer als 5280 Bytes |
| 3 | Zeile 1 ist nicht der Kopf einer ESC-Einstellungsdatei |
| 4 | die Formatversion ist keine Zahl von 1 bis 999 |
| 5 | die Formatversion liegt über 1; der Prüfstand liest Version 1 |
| 6 | die letzte Zeile ist weder `checksum` noch `edited` |
| 7 | LF- und CR-LF-Zeilenenden sind gemischt |
| 8 | die Zeile passt an dieser Stelle nicht zum Format |
| 9 | das Format kennt diesen Firmware-Namen nicht |
| 10 | die Byte-Anzahl passt nicht zur Firmware |
| 11 | die Prüfsumme passt nicht: Die Datei ist beschädigt oder geändert |
| 12 | nach der `checksum`-Zeile folgt Text |
| 13 | die Kopfzeilen widersprechen der Seite oder einander |
| 14 | der Name ist länger als 29 Zeichen |
| 15 | kein Feld und keine Zeile hat diesen Namen |
| 16 | diese Zeile steht doppelt in der Datei |
| 17 | das Feld hat keinen Wert, der so lautet |
| 18 | `Firmware` und `Layout` müssen vor den Feldern stehen |

Codes des Zurückspielens, aus `ew_restore_t` im selben Header:

| Code | Grund |
| --- | --- |
| 1 | es wurde kein Dateitext übergeben |
| 2 | eine bearbeitete Datei hat keine Prüfsumme |
| 3 | die Datei oder der ESC ist nicht AM32 |
| 4 | die Einstellungen des ESC sind nicht gelöscht |
| 5 | die Firmware des ESC ist ein CAN-Build (Controller Area Network) |
| 6 | die Seite in der Datei ist keine Seite der Revision 3 oder 4 |
| 7 | die Datei gehört zu einem anderen Pin-Code |
| 8 | die Datei gehört zu einem anderen Flash-Code |
| 9 | die Datei gehört zu einem anderen Bootloader-Protokoll |
| 10 | die Datei gehört zu einem ESC mit anderem Namen |
| 11 | die Datei enthält keinen Namen zum Vergleichen |

Eine Datei einer anderen Firmware oder eines anderen Layouts und ein Wert, den sein Feld nicht annimmt, werden nach dem Lesen der Datei abgelehnt und haben eigene Zeilen ohne Code.

## Gelöschter AM32

Liefert ein AM32 beim Auslesen seiner Einstellungen 0xFF, bietet er nur BACKUP ZURÜCKSPIELEN an und speichert kein Backup. Eine Datei wird nur angenommen, wenn ihre CRC-32-Prüfsumme gültig ist und Pin-Code, Flash-Code, Bootloader-Protokoll und Name mit denen des ESC übereinstimmen. Halte die Taste 2s, um das Backup zurückzuspielen; sie blendet dabei zu Cyan. Eine abgelehnte Datei nennt ihren Grund und ihren Code ([Ablehnungscodes](#ablehnungscodes)).

![Gelöschter AM32](img/de/motor-wire-erased.png)

![Backup zurückspielen](img/de/motor-wire-restore.png)

## Verlassen

ZURÜCK öffnet die Bestätigung VERLASSEN. Halte die Taste 2s: Der ESC verlässt seinen Bootloader, die Leitung geht auf low, das Netzteil wird ausgeschaltet, und der Pin wird wieder seinem Ausgang zugeordnet. Nicht geschriebene Änderungen gehen verloren.

Bei einem gelöschten AM32 weist die Bestätigungsseite darauf hin, dass der ESC bis BACKUP ZURÜCKSPIELEN gelöscht bleibt, der Pin zurückgegeben und das Netzteil ausgeschaltet wird. Das Halten sendet CLOSE. Bei VON HAND fordert die Seite dich auf, die Stromversorgung des ESC zu trennen.

ESCape32 hat keinen LEAVE-Befehl über die Signalleitung. Die Sitzung endet durch Aus- und Einschalten der Stromversorgung. GESCHALTET parkt die Leitung und schaltet das Netzteil aus. VON HAND parkt die Leitung und fordert dich auf, die Stromversorgung des ESC zu trennen.

![Verlassen](img/de/motor-wire-am-leave.png)

![Verlassen auf ESCape32](img/de/motor-wire-e32-leave.png)

![Verlassen auf einem gelöschten AM32](img/de/motor-wire-erased-leave.png)

## Stops und andere Schreiber

STOP im Band stoppt die Sitzung; ein laufender Schreibvorgang wird jedoch erst nach dem Zurücklesen beendet. ABBRECHEN auf der Seite wirkt sofort beim Drücken, auch während eines Schreibvorgangs. Bei einem Stopp oder beim Verlust der Stromversorgung oder der Verbindung werden offene Editoren und Bestätigungsseiten geschlossen. Die Anzeige meldet, was geschehen ist.

Nach einem Stopp oder Fehler bietet die Seite STOP LÖSEN und PIN ZURÜCK an. STOP LÖSEN löst den Stopp, behält aber den Pin. Ist der STOP des Panels gesetzt, erscheint nur PIN ZURÜCK mit `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.` STOP LÖSEN benötigt den Heartbeat, den der gesetzte STOP unterbindet. Nach dem Lösen von STOP erscheint STOP LÖSEN wieder.

Nach einem Stopp oder Fehler bleibt SUPPLY OFF auf der Seite SUPPLY eingerastet, bis der Pin freigegeben ist. Solange die Sitzung den Pin hält, kann das Netzteil daher nicht wieder einschalten. Die Seite PIN GEHALTEN bietet dann nur PIN ZURÜCK an, mit `Ein Stopp oder Fehler beendete die Sitzung: PIN ZURÜCK, dann VERBINDEN.` ENTER wird in diesem Zustand mit `SUPPLY_OFF` abgelehnt, bevor sich etwas bewegt. Eine Ablehnung mit SUPPLY OFF unter PIN GEHALTEN ohne Stopp oder Fehler zeigt nur die Ablehnungsmeldung.

Ein gehaltener Pin im Zustand `OPEN`, ohne Stopp und ohne laufenden Vorgang, hat eine eigene Seite. Sie erscheint nach ABBRECHEN, nach STOP LÖSEN oder nach einem abgelehnten ENTER. Der Ablehnungsgrund steht dort, etwa ein fehlender PD mini oder eine Spannung zu nah an der Quellspannung. VERSORGUNG, SPANNUNG, STROMBEGRENZUNG, EINSTIEGSZEIT und AUS-ZEIT sind nur lesbar. Die Seite bietet NEUSTART mit einem 2s-Halten von Grün zu Rot und PIN ZURÜCK an. Nach einem Stopp oder Fehler, auch nach STOP LÖSEN, steht jedoch nur PIN ZURÜCK zur Verfügung.

NEUSTART sendet die aktuellen Werte der Sitzung. Diese folgen SUPPLY bis zu einer eigenen Eingabe; es sind nicht die Werte des letzten VERBINDEN. VON HAND zeigt weder Spannung noch Strombegrenzung. Ändert sich ein Wert während des Haltens, wird das Halten abgebrochen. Nach ABBRECHEN nennt die Meldung dies als Ursache. ZURÜCK nennt die Taste, die den jeweiligen Schritt beendet.

Eine Meldung bleibt während des Schritts, in dem sie entstand, und auf der anschließenden Seite sichtbar. Der nächste Druck auf eine sichtbare Taste löscht sie; ein Druck auf eine leere Stelle tut dies nicht. Erscheint VERBINDEN mit freiem Pin und ohne laufenden Vorgang, werden alle Meldungen gelöscht, außer `LEFT`, dem Verbindungszustand und dem Fehler, der den Vorgang beendet hat. Dieser Fehler verschwindet beim nächsten Tastendruck. Ein Verbindungsverlust schließt in jedem Schritt offene Tastenfelder, Auswahllisten und Bestätigungsseiten. Seine Meldung ersetzt die Meldung zu ABBRECHEN.

Hält ein anderer Programmierzugriff den Pin, etwa die Prüfstandskonsole oder
eine Sitzung vor einem Panel-Neustart, bietet die Seite PIN FREIGEBEN mit
2s-Halten an. Sie nennt den GPIO und den Slot oder Port des Pins. Das
Einschalten wird abgelehnt, solange ein Pin gehalten wird; die Warnung nennt die
ESC-Programmierung.

![Gestoppt](img/de/motor-wire-stopped.png)

![Gestoppt durch den STOP des Panels](img/de/motor-wire-stopped-band.png)

![Pin gehalten](img/de/motor-wire-held.png)

![Pin gehalten nach einem Stop](img/de/motor-wire-held-stop.png)

![Pin gehalten, VON HAND](img/de/motor-wire-held-hand.png)

![Pin kam nicht zurück](img/de/motor-wire-not-back.png)

![Einen Pin eines anderen Schreibers freigeben](img/de/motor-wire-release.png)

![Anderer Schreiber](img/de/motor-wire-other.png)
