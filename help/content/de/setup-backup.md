---
screen: none
title: Sicherung und Formatieren der Karte
order: 61
---

# Sicherung der Einstellungen

Das Panel hält seine Einstellungen im NVS (non-volatile storage) seines eigenen Flash. Ein vollständiges Flashen löscht sie und mit ihnen die Bindungen von Dial, Modulen und IMU. Die Sicherung legt Kopien auf die Karte, in `BENCH/SETUP`, als Textdateien, die ein Mensch liest und bearbeitet.

## Einstellungen sichern und Einstellungen laden

Zwei Zeilen am Ende von [SETUP > SD CARD](setup.md#sd-card):

![SD CARD am Ende der Liste](view:setup-card-backup)

| Zeile | Was Antippen tut |
|---|---|
| Einstellungen sichern | schreibt die gespeicherten Einstellungen als `BENCH/SETUP/SETTINGS.TXT` und ersetzt die vorhandene. Die Zeile zeigt `SCHREIBT`, `GESCHRIEBEN`, `KARTE VOLL` oder `FEHLER, CODE n`. Ohne Karte nimmt sie kein Antippen, ebenso nicht, solange SPEICHERN angeboten ist: Die Datei enthält, was das Panel gespeichert hat, keine Änderung. |
| Einstellungen laden | öffnet BACKUP. Bei SERVO oder MOTOR EIN nimmt sie kein Antippen. |

## Die automatischen Kopien

Jedes Mal, wenn das Panel seine Einstellungen mit eingesteckter Karte ins NVS schreibt, schreibt es auch eine Kopie: `AUTO1.TXT` ist die neueste, `AUTO2.TXT` und `AUTO3.TXT` die beiden davor. Eine Kopie wird zuerst ganz als `AUTO.TMP` geschrieben, erst dann rücken die anderen weiter; eine volle Karte lässt die Kopien, wie sie waren. Eine Kopie, die die Karte nicht erreicht, steht einmal im Meldeband, `Die Kopie der Einstellungen fehlt: Die Karte ist voll. Lösche Dateien in FILES.` oder `Die Kopie der Einstellungen wurde nicht geschrieben. Lege die Karte neu ein (Code n).`; der nächste Fehler steht erst nach einer gelungenen Kopie wieder dort. Eine fehlgeschlagene Kopie ist kein Fehler des Prüfstands: SERVO, MOTOR, Ausgänge und Netzteil bleiben, wie sie sind. Solange BACKUP zu sehen ist, wartet eine Kopie und wird geschrieben, sobald BACKUP verlassen wird.

## BACKUP

![BACKUP mit der neuesten Kopie gewählt](view:setup-backup)

- Jede Datei zeigt ihr Datum und die Panel-Version, die sie schrieb. `Datum unbekannt`: Die Uhr des Panels war nicht gestellt; das Panel stellt sie nur über das Netz.
- Tippe auf eine Datei, um sie zu wählen. 2s HALTEN ZUM LADEN lädt sie; Loslassen vor 2s zeigt `Halte 2s, um die Einstellungsdatei zu laden.` Bei SERVO oder MOTOR EIN nimmt die Taste keinen Druck.
- ZURÜCK oder das Home-Tag führt zurück zu SD CARD.
- Eine Karte, die gezogen oder getauscht wird, während BACKUP zu sehen ist, leert Liste und Wahl. Eine Datei, die nach deiner Wahl neu geschrieben wurde, lädt nichts: `Einstellungsdatei auf der Karte geändert: neu wählen.` erscheint, und die Liste wird neu gelesen.

Laden ersetzt alle Einstellungen: durch den Wert der Datei oder den Standardwert, wo die Datei keinen hat. Die Werte gelten sofort und werden ins NVS geschrieben, sobald der Prüfstand ruht. Die Antwort nennt jede Zeile, die das Panel abgelehnt hat, mit Zeilennummer, Schlüssel, Code und Grund:

![Eine von Hand bearbeitete Datei geladen, drei Zeilen abgelehnt](view:setup-backup-loaded)

| Code | Grund |
|---|---|
| 1 | nicht Schlüssel = Wert |
| 2 | unbekannter Schlüssel |
| 3 | Schlüssel doppelt: Die erste Zeile zählt |
| 4 | Wert nicht lesbar: keine Zahl, keine Option, nicht ON oder OFF, ein Text ohne Anführungszeichen |
| 5 | außerhalb des Bereichs, oder ein Pin, den die Einstellung nicht nimmt |
| 6 | Text zu lang: über 23 Bytes |
| 7 | folgt einer anderen: `sns_scl` folgt Sensor SDA |
| 8 | belegt, bleibt |

Eine Datei ohne `end` als letzte Zeile ist abgeschnitten und lädt nichts: `abgelehnt: Code 6`. Eine Datei eines neueren Formats zeigt Code 5.

## Das Angebot beim Start

Ein Panel, das nur mit den Standardwerten startet, liest die neueste Datei der Karte. Hält sie andere Einstellungen, öffnet BACKUP über dem [Menü](overview.md), sobald SERVO und MOTOR AUS sind, mit dieser Datei gewählt. 2s HALTEN ZUM LADEN lädt sie; ÜBERSPRINGEN oder das Home-Tag führt zurück ins Menü. Bevor das Angebot beantwortet ist, wird keine automatische Kopie geschrieben.

![Das Angebot beim Start](view:setup-backup-offer)

## Nicht in der Datei

Das WLAN-Heimnetz und sein Passwort, HOTSPOT-PASSWORT und ZUGANGSCODE bleiben draußen: Eine Karte wird von jedem Computer gelesen, in den sie kommt, und eine geladene Datei darf den Zugangscode nicht abschalten. Nach einem vollständigen Flashen setzt du sie auf [WLAN](wifi.md) neu.

## Eine Datei bearbeiten

| Zeile | Was sie ist |
|---|---|
| `rcbench settings, format 1` | die erste Zeile: das Format der Datei |
| `Panel: 0.24.1` | die Panel-Version, die sie schrieb |
| `Written: 2026-12-28 14:05:33 UTC` | ihr Datum; ohne gestellte Uhr steht dort not known |
| `pack_cells = 6  # Cells, 1 to 14S` | eine Einstellung: Schlüssel, Wert und ein Kommentar mit Name und Bereich |
| `theme = DARK  # Theme: DARK, LIGHT` | eine Auswahl, mit dem englischen Text ihrer Option |
| `srv_dut = "SERVO"` | ein Text, in doppelten Anführungszeichen |
| `end` | die letzte Zeile |

Eine Zeile je Einstellung, `<Schlüssel> = <Wert>`; `#` beginnt einen Kommentar. Eine Zahl wie geschrieben, ein Schalter und eine Auswahl mit dem englischen Wort, das die Datei schreibt, ein Text in doppelten Anführungszeichen. Behalte die letzte Zeile, `end`.

## Karte formatieren

Die letzte Zeile von [SETUP > SD CARD](setup.md#sd-card) löscht die Karte und gibt ihr ein neues Dateisystem: bis 32GB FAT32, ab 64GB exFAT. Eine Karte bis 2GB bekommt FAT16.

![KARTE FORMATIEREN mit dem, was auf der Karte ist](view:setup-format)

1. Lies, was auf der Karte ist. Eine Karte, die das Panel nicht lesen kann, zeigt keine Zahlen.
2. Willst du die Dateien behalten, tippe auf WI-FI: ERST HERUNTERLADEN und lade die ganze Karte als eine ZIP-Datei herunter.
3. Halte 2s HALTEN ZUM FORMATIEREN 2s lang. Loslassen vor 2s löscht nichts.
4. Lass die Karte stecken und das Panel eingeschaltet, bis `Formatiert:` erscheint.

Die Zeile über den Tasten sagt, warum die Taste keinen Druck nimmt: SERVO oder MOTOR EIN, ein eingeschaltetes Netzteil, ein Lauf, der aufgezeichnet wird, eine offene Programmierung, ein Update, eine Datei, die gerade geschrieben wird, oder ein offener Download.

![Ein Download sperrt die Taste](view:setup-format-held)

Die Einstellungen des Panels und die Zählung der Servo-Etiketten bleiben. SETUP > UPDATES holt die Druckerdateien wieder. Die alten Dateien werden nicht überschrieben: Ein Programm zur Wiederherstellung findet sie vielleicht noch.

![Ein Schreiben schlug fehl](view:setup-format-failed)

Nach `Abgebrochen:` ist die Karte gelöscht und nicht formatiert. Lege sie ein, tippe auf AKTUALISIEREN und formatiere sie noch einmal. Kommt dieselbe Meldung wieder, nimm eine andere Karte.

## Verwandte Seiten

- [Setup](setup.md)
- [WLAN](wifi.md)
- [Files](files.md)
