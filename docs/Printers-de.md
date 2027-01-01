# Druckerdateien für Etikettendrucker

<sub>[English](Printers.md) · **Deutsch**</sub>

Eine Druckerdatei beschreibt dem Panel einen Etikettendrucker mit
Bluetooth LE (Low Energy, BLE): wie eine Suche ihn findet, sein
GATT-Layout (Generic Attribute Profile), seinen Kopf, seinen Bilddatenstrom,
seine Befehle, seine Antworten und die Schritte eines Auftrags. Die Datei
ist Text und hält nur Daten. Nichts darin wird ausgeführt, als Symbol
nachgeschlagen oder als Pfad benutzt. Das Format steht in
[protocols/printers/README.md](../protocols/printers/README.md); die Engine,
die eine Datei ausführt, ist [protocols/prnengine](../protocols/prnengine/README.md).

Die Firmware trägt eine Datei, `supvan-t50m-pro.prn` für den Supvan T50M
Pro, eingebaut. Weitere Dateien liegen auf der SD-Karte (Secure Digital).
Ohne Karte gibt es nur die eingebaute Datei: das Panel hält keine
Druckerdatei in seinem Flash.

## Drucker mit einer Datei

| Drucker | Datei | Woher sie kommt | Etiketten |
| --- | --- | --- | --- |
| Supvan T50M Pro | `supvan-t50m-pro.prn` | eingebaut; auch im Bündel des Release | 15 bis 48mm breit, 20 bis 100mm lang; der Drucker meldet die Rolle; GEDRUCKT, wenn sein Zähler der restlichen Etiketten um 1 fällt |
| ORGSTA S001 | `orgsta-s001.prn` | das Bündel des Release (DRUCKERDATEIEN) oder die Karte | 12mm breit, das schmale Layout; Länge und Lücke nicht gemessen, die Datei bietet 12 x 30mm; GEDRUCKT, wenn beschäftigt erst gesetzt, dann gelöscht wird |

Der ORGSTA S001 hat einen Kopf mit 96 Punkten: 12mm bei 8 Punkten/mm. Ein
Etikett unter 15mm Breite nimmt das schmale Layout:

| Etikett | QR-Code (Quick Response) | Unter dem Code |
| --- | --- | --- |
| mindestens 75 Punkte breit, unter 15mm | 3 Punkte je Modul, mittig, 4 Punkte vom oberen Rand; Version 1 ist mit Ruhezone 75 Punkte breit, Version 2 (eine ID mit 21 bis 23 Zeichen) 87 Punkte, Version 3 99 Punkte | DUT NAME allein in der größten Schrift, die ihn in 1 oder 2 Zeilen hält, sonst Präfix und Seriennummer der ID; das Testetikett behält `RCBENCH` und die Version |
| unter 75 Punkten, oder ein Code höher als das Etikett weniger 28 Punkte | keiner: `ZU KLEIN: NIMM EIN GRÖSSERES ETIKETT` | |

Auf 12 x 30mm (96 x 232 Punkte) steht Version 1 bei x 10, der Text
beginnt 83 Punkte vom oberen Rand: `KST_X10-` in 10x20 und `0000A` in
16x28, oder `WING LEFT` in zwei Zeilen 16x28. Beides braucht etwa 20mm
Etikett; 30mm lassen etwa 90 Punkte frei. Ob ein Telefon oder ein Scanner
einen Code mit Modulen von 3 Punkten (0,375mm) vom gedruckten Etikett
liest, ist nicht bekannt: die Station prüft es am S001.

Drucker lesen fragt den Status ab; Papier leer beendet es mit `KEIN ETIKETT: LEGE EINE ROLLE EIN`. Der Druckauftrag der Datei:

1. Status (0x10), bis beschäftigt gelöscht ist, 5s. Papier leer beendet
   den Auftrag mit `KEIN ETIKETT: LEGE EINE ROLLE EIN`, hier und in den Abfragen von Schritt 5.
2. Geschwindigkeit 3, Dichte 9, ein Vorlauf von 8 Punkten.
3. Das Rasterbild: Zeilen zu 12B, in Blöcken von höchstens 288B, jeder
   Rahmen in Stücken von höchstens 180B geschrieben.
4. Die Lückensuche über 408 Punkte.
5. Status alle 100ms: beschäftigt gesetzt binnen 3s, dann gelöscht binnen
   15s, ist GEDRUCKT. Ohne beides endet der Auftrag SENT: kein Nachweis in
   eine der Richtungen.

Der S001 meldet keine offene Klappe. Bei offener Klappe verstummt sein
Status und er lehnt den nächsten Schreibvorgang ab (ATT, Attribute
Protocol, Fehler 0x0E); die Datei bildet beides auf `KEINE ANTWORT: SCHALTE AUS UND EIN` ab. Für den S001 nicht bekannt: die Bereiche von Geschwindigkeit
und Dichte, der komprimierte Rastertyp 0x07, mehr als ein Etikett je
Auftrag, und Länge und Lücke seiner Etiketten (die Datei bietet eine Rolle
von 12 x 30mm ohne Lücke).

## Wohin eine Datei gehört

| Ort | Was er hält |
| --- | --- |
| `BENCH/PRINTER/CONF/` | die Druckerdateien der Karte, `<id>.prn`, höchstens 16 |
| die Firmware | `supvan-t50m-pro.prn`, Version 1 |

- Der Name einer Datei ist ihre ID und `.prn`: die Datei mit
  `id niimbot-b1` heißt `niimbot-b1.prn`. Ein anderer Name ist E17.
- Eine Datei hält höchstens 8.192B, höchstens 256 Zeilen zu je höchstens
  120B.
- Das Panel liest den Ordner beim Start und bei DATEIEN NEU LESEN (SETUP >
  WIRELESS > DRUCKER, Treiber). Eine später kopierte, geänderte oder
  gelöschte Datei wird beim nächsten der beiden gelesen.
- FILES kopiert, löscht und bearbeitet Dateien im Ordner wie in jedem
  anderen Ordner des Bedieners. Der Ordner selbst bleibt: FILES löscht und
  benennt ihn nicht um. Eine im Editor gespeicherte Datei wird beim
  nächsten Start oder DATEIEN NEU LESEN gelesen; der Editor sagt das nach
  dem Speichern.
- Die 17. `.prn`-Datei und jede weitere wird nicht gelesen: die
  Treiberliste zeigt `E31: n UNGELESEN`. Welche 16
  das Panel liest, folgt der Reihenfolge, in der die Karte sie listet.
- Eine Datei, die die Karte nicht ganz herausgibt, ist E32.

## Welche Datei einen Drucker treibt

Der Treiber des gebundenen Druckers ist die ID in der Einstellung
`prn_drv`. BINDEN auf SEARCH schreibt die ID der Datei, die bei der Suche
passte; die Liste der Treiber-Zeile ändert sie. Ein Bench, der vor den
Druckerdateien an einen Drucker gebunden wurde, hat `prn_drv` auf dem
Vorgabewert `supvan-t50m-pro`.

Das Panel liest die Datei eines neuen Treibers im Logger-Task. Ein
Etikett, Testetikett oder eine Abfrage, die davor angefordert wird, wartet
auf diese Datei und zeigt VERBINDET; danach läuft sie mit dem neuen
Treiber. Ein Abbruch beendet sie ohne Bluetooth-Aktion.

Von den Dateien einer ID treibt eine den Drucker:

| Fall | Treiber |
| --- | --- |
| eine Kartendatei mit der ID der eingebauten, höhere Version | die Kartendatei |
| eine Kartendatei mit der ID der eingebauten, gleiche oder niedrigere Version | die eingebaute Datei |
| eine Kartendatei abgelehnt | die eingebaute Datei dieser ID, falls es sie gibt; die Treiberliste zeigt die Ablehnung |
| eine Kartendatei mit einer ID, die die Firmware nicht trägt | die Kartendatei |
| `prn_drv` nennt eine ID, zu der keine Datei lädt | keiner: DRUCKEN, Drucker lesen und Testetikett enden mit `KEINE DRUCKERDATEI: SIEHE UPDATES` und bauen keine Verbindung auf |

So erreicht eine korrigierte Datei den Bench ohne Firmware-Release: die
Kartendatei mit höherer `version` übernimmt, und ihr Entfernen bringt beim
nächsten DATEIEN NEU LESEN die eingebaute Datei zurück.

## Was eine Suche listet

Eine Suche (Drucker suchen, 10s) hält jedes werbende Gerät gegen jede
geltende Datei. Ein Gerät wird gelistet, wenn die `match`-Zeilen einer
Datei für es gelten: jede Art von Zeile, die die Datei nutzt, muss
mindestens einmal treffen (`oui`, `name` oder `iname`, `svc`). Die Zeile
der Liste nennt Gerät und Datei, etwa `T0205C2608247368  T50M PRO
-55dBm`. Von mehreren Dateien gewinnt die mit der höchsten Punktzahl:
`oui` 4, `name` oder `iname` 2, `svc` 1, je getroffener Art addiert.
Gleiche Punktzahlen gehen an die eingebaute Datei, dann an die Kartendatei
mit der kleineren ID in Byte-Reihenfolge.

Ein Gerät, zu dem keine Datei passt, wird nicht gelistet. Eine Suche, die
Geräte gehört hat und zu keinem eine Datei fand, zeigt `KEINE DRUCKERDATEI PASST (n GEHÖRT): SIEHE UPDATES`.

## Die Treiber-Zeile

| Wert | Bedeutet |
| --- | --- |
| `T50M PRO V1 EINGEBAUT` | die eingebaute Datei treibt den Drucker |
| `NIIMBOT B1 V2 KARTE` | eine Kartendatei treibt ihn |
| `DATEIFEHLER E07 ZEILE 12` | keine Datei mit der ID aus `prn_drv` lädt, und ihre Kartendatei ist in Zeile 12 abgelehnt |
| `KEINE DRUCKERDATEI: SIEHE UPDATES` | es gibt keine Datei mit der ID aus `prn_drv` |

Tippen öffnet die Treiberliste ([Bildschirme: SETUP](Screens-setup-de.md), WIRELESS:
der Etikettendrucker): die geltenden Dateien, die zum gebundenen Drucker
am besten passende zuerst; die abgelehnten Kartendateien mit Code und
Zeile; die Kartendateien, die eine eingebaute Datei übertrifft; die nicht
gelesenen Dateien; DATEIEN NEU LESEN. Tippen auf eine geltende Datei macht
sie zum Treiber. Die Liste zeigt höchstens 8 Zeilen; eine längere zeigt
ihre ersten 7 und DATEIEN NEU LESEN. `print files` auf der Konsole listet
jede Datei ([BenchConsole-de.md](BenchConsole-de.md)).

Eine Druckerdatei mit `roll source fixed` beschreibt einen Drucker, der
keine Rolle meldet. Ihre Rolle-Zeile listet die Rollen der Datei; die
angetippte bleibt in `prn_roll` als `40x30` und wird für das Layout
genommen. Vorgabe ist die erste Rolle der Datei. Die Zeile zeigt die
gewählte Rolle; eine neue Wahl verwirft die Rolle, die der letzte Auftrag
gemeldet hat.

## Druckerdateien eines Release

Die Zeile DRUCKERDATEIEN auf SETUP > UPDATES > OPTIONEN > Einzelne Updates >
FIRMWARE DER FUNKGERÄTE ([Die Funkgeräte](Screens-setup-de.md#die-funkgeräte))
holt die Dateien der Etikettendrucker des Release, das das Panel ausführt: ein
signiertes Text-Asset, `rcbench-printers-vX.Y.Z.txt`, das jede Datei aus
`protocols/printers/` enthält. Ihre Zeile lautet
`Release 0.24.0, nach BENCH/PRINTER/CONF.`; nach einem Laden
`0.24.0: 2 neu, 1 behalten, 0 Fehler.`, in der Warnfarbe, solange eine Datei
fehlschlug. Das Laden nimmt den Download-Weg der Geräte-Images
([Geräte-Images](Screens-setup-de.md#geräte-images)): das Heimnetz,
`SHA256SUMS`, die Datei mit höchstens 65.536B und ihre `.sig`. Das Halten zeigt
`DOWNLOAD 43%`, dann `DATEIEN WERDEN GEPRÜFT`; es ist dann grau, ebenso solange
ein anderes Update oder Image unterwegs ist und wenn WLAN nicht mit dem Panel
startete. Solange das Laden läuft, ist das Halten der Gerätezeilen grau. Ein
Download braucht, was der eines Geräte-Images braucht: ein Heimnetz, SERVO und
MOTOR AUS, keinen Log-Lauf, kein anderes Update. Das Laden braucht zudem die
SD-Karte.

Nur ein Paket, dessen Signatur unter dem rcbench-Release-Schlüssel
gültig ist, wird gelesen, was auch immer `RCBENCH_SIGN_ENFORCE` sagt
([Signaturen der Releases](ReleaseSignatures-de.md)). Jede Datei darin besteht den Leser der
Druckerdateien, bevor die erste geschrieben wird. Eine Datei kommt über
`<id>.NEW` nach `BENCH/PRINTER/CONF/<id>.prn`; eine Kartendatei dieser id
heißt `<id>.OLD`, bis die neue ihren Namen hat, und bekommt ihn zurück,
wenn ein Schritt fehlschlägt. Ein Laden, und jedes Lesen des
Ordners beim Start und bei DATEIEN NEU LESEN, macht zuerst einen Abbruch
rückgängig: ein `<id>.OLD` ohne `<id>.prn` bekommt seinen Namen zurück,
ein `<id>.NEW` wird entfernt. Während ein Laden im Ordner arbeitet, wartet das ganze Lesen: keine Wiederherstellung, kein Durchgang und kein Lesen einer Datei. Das Panel behält seinen Index und liest den Ordner im ersten Frame nach dem Ende des Ladens. Dasselbe gilt für das Lesen der Datei des Treibers. FILES und der Web-Dateimanager antworten `BUSY` (HTTP 423) auf einen Aufruf im Ordner, solange ein Laden oder das Lesen des Ordners darin arbeitet; ein Laden oder ein Lesen des Ordners wartet, bis ihre Aufrufe enden. Nichts wartet in einer Schleife: das Laden, das Lesen des Ordners und das Lesen des Treibers versuchen es in einem späteren Frame erneut. Ein `<id>.OLD`, das sich nicht lesen oder umbenennen lässt, bleibt, wie es ist: das Laden schreibt für diese id nichts, zählt sie als Fehler, und das Band sagt `<id>.OLD bleibt und wird nicht überschrieben: in <id>.prn umbenennen.` Geschrieben wird nur dann, wenn die Karte keine Datei dieser id oder eine mit kleinerer
`version` hat. Eine Kartendatei gleicher oder höherer Version bleibt; eine
Kartendatei, die der Leser ablehnt, bleibt auch, damit eine Datei in
Bearbeitung nicht ersetzt wird. Dateien anderer ids bleiben. Ein zweites
Laden desselben Release schreibt nichts.

Ein Laden, das nichts schreibt, zeigt seinen Code in der Zeile, und das
Band sagt `Druckerdateien: nichts geschrieben (B13): nicht vom
Release-Schlüssel signiert`:

| Code | Ursache |
| --- | --- |
| `Dnn` | der Download endete ohne die Datei: `nn` ist das Ende des Jobs, seine Worte die des Downloads auf UPDATES |
| `S01` | keine SD-Karte, oder der Ordner ließ sich nicht anlegen |
| `B01` | das Paket ist leer oder über 65.536B |
| `B02` | kein Paket der Form 1 |
| `B03` | das Paket nennt ein anderes Release |
| `B04` | eine `file`-Zeile außer ihrer Form |
| `B05` | keine Datei oder über 16 Dateien |
| `B06` | eine id auf zwei `file`-Zeilen |
| `B07` | eine `begin`-Zeile fehlt oder steht außer der Reihe |
| `B08` | der Block einer Datei außer seiner Form |
| `B09` | SHA-256 einer Datei weicht von ihrer Zeile ab |
| `B10` | der Leser der Druckerdateien lehnt eine Datei ab: ihre id, `E07 LINE 12` |
| `B11` | die `version` einer Datei weicht von ihrer Zeile ab |
| `B12` | kein `end-bundle`, oder Bytes danach |
| `B13` | das Release hat keine Signatur für das Paket |
| `B14` | die Signatur passt nicht zum Release-Schlüssel |

Der Teil auf der Karte läuft auf der Task `prnfetch`
([Leistung: Stacks](Performance-de.md#stacks)). Kein Ausgang ändert für ein
Laden seinen Zustand.

## Fehlercodes

Eine abgelehnte Datei zeigt ihren Code und ihre Zeile. Zeile 0 ist die
Datei als Ganzes.

| Code | Ursache | Code | Ursache |
| --- | --- | --- | --- |
| E01 | leer oder über 8.192B | E17 | id ist nicht der Dateiname |
| E02 | ein Byte außerhalb des Zeichensatzes | E18 | frag über `mtu_min` - 3 |
| E03 | eine Zeile über 120B | E19 | eine Speed-Tabelle außer Reihe |
| E04 | über 256 Zeilen | E20 | keine `match`-Zeile |
| E05 | kein `rcbench printer, format 1` oder ein höheres Format | E21 | `dot0` nicht rechtwinklig zu `feed` |
| E06 | unbekannter Schlüssel oder Unterschlüssel | E22 | `{data}` fehlt, doppelt oder außerhalb eines Rahmens |
| E07 | ein Wert außerhalb seines Bereichs oder seiner Form | E23 | `rows` mit `chunk` oder `compress lzma_lit` |
| E08 | ein Schlüssel doppelt | E24 | ein Schritt, dessen Zeilen nicht zusammenpassen |
| E09 | ein nötiger Schlüssel fehlt | E25 | `relink` auf einen Schritt außerhalb des Druckauftrags |
| E10 | über 16 Vorlagen oder eine Vorlage über ihren Tokens | E26 | `abort`-Bereich nicht in der Reihenfolge des Druckauftrags |
| E11 | ein unbekannter Platzhalter oder eine unbekannte Kodierung | E27 | `roll source` ohne seine Rollen oder Felder |
| E12 | ein Bereich, der nicht in seinem Rahmen liegen kann | E28 | über 8 Antworten, 24 Felder, 12 Fehler oder 24 Schritte |
| E13 | ein Feld hinter dem min seiner Antwort | E29 | ein Name mit einem Zeichen außerhalb seines Satzes |
| E14 | eine unbekannte Vorlage, ein unbekanntes Feld oder eine unbekannte Variable | E30 | eine Tabelle über ihrer Kapazität |
| E15 | ein Schritt eines Auftrags unbekannt, doppelt, der Datenschritt falsch platziert, oder `else SENT` vor ihm | E31 | eine 17. Datei oder spätere: nicht gelesen |
| E16 | kein `end` oder eine Zeile danach | E32 | die Datei ließ sich nicht ganz lesen |

E01 bis E30 sind die des Lesers ([protocols/printers/README.md](../protocols/printers/README.md),
"Error codes"); E31 und E32 die des Kartenordners.

Auch eine Datei, die der Leser annimmt, kann einen Auftrag mit
`DRUCKERDATEI FEHLERHAFT: LADE NEU` beenden: ein Wert zu groß für seine Kodierung, ein
Prüfsummen- oder Längenbereich außerhalb des fertigen Rahmens, oder ein
Auftrag über 120s.

## Grenzen

- Der Treiber des gebundenen Druckers wird beim Übernehmen erneut von der
  Karte gelesen. Eine nach dem letzten Lesen auf der Karte geänderte und
  beim Übernehmen abgelehnte Datei lässt keinen Treiber: `KEINE DRUCKERDATEI: SIEHE UPDATES` bis DATEIEN NEU LESEN.
- Die am besten passende Datei der Treiberliste wird nur aus Adresse und
  Name des gebundenen Druckers bestimmt; eine Datei, die über einen
  angezeigten Dienst passt (`match svc`), kommt nicht nach vorn.
- Die Liste einer Suche nennt die Dateien des letzten Lesens. DATEIEN NEU
  LESEN während einer Suche wird abgelehnt.
- Ein PRINT, der mit SENT endet (kein Nachweis), zeigt auf der Karte
  GEDRUCKT wie einer mit Nachweis.
- Ein Etikett unter 75 Punkten Breite wird abgelehnt (`ZU KLEIN: NIMM EIN GRÖSSERES ETIKETT`); die Datei des T50M Pro hält ihre Rollen bei 15mm und mehr.
