---
screen: ANALYSER
title: Receiver
order: 40
---

# Receiver

RECEIVER zeigt die Daten eines S.BUS-, SUMD-, CRSF- oder JETI-EX-Bus-Empfängers oder eines PPM-Summensignals: sechzehn Kanäle mit ihrem Verlauf, zwei digitale Kanäle, die Frame-Rate und die Zähler des Decoders. Öffne die Seite über die Kachel RECEIVER im [Menü](overview.md). Die Kachel trägt die Markierung SIMULIERT, solange der IOmcu keine Empfänger-Pages hat (Boards 3 und 4 und ein IOmcu vor Link 4.51).

## Einen Empfänger anschließen

![Die Seite RECEIVER am rbmod-Träger](view:analyser-rbmod)

Schließe einen S.BUS-, SUMD-, CRSF- oder EX-Bus-Empfänger an eine Position von J1 an: Signal an den Signalpin, Masse an Masse, seine Versorgung an den Versorgungspin der Position. Wähle die Position im Port-Feld, `PROGP01  GPIO 0` bis `PROGP04  GPIO 15` (beim Carrier V1 GPIO 15 bis GPIO 14), und schalte die Versorgung des Empfängers mit PROG 5V EIN ein, einem 2s-Halten im linken Feld unter den Spuren. Auf einem Board ohne PROG 5V speist das Feld der Servoversorgung auch den Empfänger ([Servoversorgung](#servoversorgung)). Die Seite fordert die Leitung beim IOmcu an, solange sie oben ist. Die Bench darf dabei auf ARMED schalten und ihre anderen Ausgänge treiben; nur die PWM des gehaltenen Ports ist blockiert.

![Die Portliste](view:analyser-rbmod-ports)

Wähle den Bus im Bus-Feld: AUTO versucht nacheinander S.BUS, SUMD, CRSF, EX250, EX125 und PPM, je 600ms, und behält den Bus, der Frames sendet (die Zeile BUS zeigt `TESTE`, solange ein Bus geprüft wird, und `AUTO`, sobald einer gefunden ist); oder wähle S.BUS (invertiert, 100000 Baud, 8E2), SUMD (115200 Baud, 8N1) oder CRSF (416666 Baud, 8N1; ein ExpressLRS-Empfänger mit 420000 Baud wird ebenfalls gelesen), EX125 oder EX250 (JETI EX Bus mit 125000 oder 250000 Baud, 8N1) oder PPM (ein PPM-Summensignal von 4 bis 16 Kanälen). Ein Bus mit weniger als 16 Kanälen im Frame lässt die Spuren dahinter leer.

![Die Seite RECEIVER mit SUMD](view:analyser-sumd)

Ein CRSF-Empfänger mit einer anderen Baudrate zeigt KEIN SIGNAL: stelle seine serielle Rate auf 420000. CRSF hat kein Failsafe-Flag. Ein Empfänger im Failsafe sendet entweder keine Kanalframes mehr, was nach 250ms KEIN SIGNAL zeigt, oder sendet seine Failsafe-Werte, die LIVE zeigen. Der Linkbericht (RSSI, LQ, SNR) steht an der Stelle von CH17 und CH18.

![Die Seite RECEIVER mit CRSF](view:analyser-crsf)

Ein IOmcu ab Link 4.59 zählt jeden SUMD- und CRSF-Frame, bis zu 1000 je Sekunde. Ein älterer kann bei CRSF ab 250Hz und bei SUMD mit 32 Kanälen Frames auslassen: RATE zeigt dann zu wenig, LEITUNG wächst, und die Zeile unter LIVE lautet `Frames fehlen. IOmcu aktualisieren.` bis 3000ms nach dem letzten fehlenden Frame.

![CRSF an einem IOmcu, der Frames auslässt](view:analyser-crsf-old)

Auch EX Bus hat kein Failsafe-Flag: Ein JETI-Empfänger ohne Sender sendet keine Kanalpakete, was nach 200ms KEIN SIGNAL zeigt. Die Bench hört an der EX-Bus-Leitung nur zu.

![Die Seite RECEIVER mit EX Bus](view:analyser-exbus)

PPM trägt alle Kanäle auf einer Leitung und hat kein Failsafe-Flag: Die Zeile unter LIVE lautet `PPM kennt kein Failsafe-Flag.` Ein Empfänger im Failsafe sendet entweder keine Pulse mehr, was nach 100ms KEIN SIGNAL zeigt, oder sendet weiter eine Position, die LIVE zeigt. FRAMES VERLOREN steht an der Stelle von CH17 und CH18 und zählt die Frames, die ein verlorener Record von Flanken zerschnitten hat. Ein Signal von 14 bis 16 Kanälen mit Frames unter 20ms ist mehr, als der IOmcu dem Panel reicht (100 Blöcke pro Sekunde): Frames gehen verloren und werden gezählt. Der Pin verträgt höchstens 5,0V. PPM braucht einen IOmcu ab Link 4.57; bei einem älteren steht die Zeile abgesetzt, und ein Tipp darauf wählt nichts.

![Die Seite RECEIVER mit PPM](view:analyser-ppm)

![Die Busliste bei einem IOmcu vor Link 4.57](view:analyser-ppm-list)

![Die Seite RECEIVER mit AUTO beim Prüfen](view:analyser-auto)

![Die Seite RECEIVER mit AUTO auf dem gefundenen Bus](view:analyser-auto-found)

## Ausgänge wählen

![Der Reiter ZUORDNEN mit vier Servoausgängen](view:analyser-map)

DURCHLEITUNG gibt Empfängerkanäle an die Servo-PWM-Ausgänge, die du auf dem Reiter ZUORDNEN wählst. Jeder Servo-PWM-Ausgang hat ein Feld mit dem Kanal, dem er folgt, `GPIO 0 <- CH1`, oder `KEINER`.

1. Tippe einen Ausgang an.
2. Tippe in seiner Liste K 1 bis K 16 an. UMKEHREN dreht die Richtung um, ENTFERNEN nimmt den Kanal weg.

![Die Liste eines Ausgangs](view:analyser-map-list)

Die Wahl bleibt nach einem Neustart erhalten. Bei ARMED lässt sie sich nicht ändern: Schalte erst auf SAFE. Zeigt der Reiter `Kein Ausgang steht auf SERVO PWM: Tippe auf OUTPUTS ÖFFNEN.`, tippe OUTPUTS ÖFFNEN an und belege dort zuerst den Ausgang des Servos.

DURCHLEITUNG nimmt S.BUS, SUMD, CRSF und PPM. Bei AUTO nimmt sie den Bus, den AUTO gefunden hat; solange keiner gefunden ist, sagt die Fußzeile `AUTO FAND NICHTS: WÄHLE BUS`. CRSF braucht einen IOmcu ab Link 4.60; bei einem älteren sagt die Fußzeile `CRSF AB 4.60: AKTUALISIERE IHN`. Bei CRSF und PPM folgen die Ausgänge dem, was der Empfänger im Failsafe sendet. Stelle ihn so ein, dass er nichts sendet: der Puls endet dann bei CRSF 250ms und bei PPM 100ms nach dem letzten Frame.

## Servoversorgung

![Die Servoversorgung an, der Prüfstand ARMED von RECEIVER aus](view:analyser-sup-on-armed-raw-rbmod)

DURCHLEITUNG und ARM schalten keine Versorgung. Die Servos an den zugeordneten Ausgängen laufen am PD mini oder an einem eigenen BEC (battery eliminator circuit). Das Feld rechts von PROG 5V schaltet den PD mini für die Servoausgänge an J2 ein: Halte `6.00V EIN` für 2s. Der Knopf nennt die Spannung, die Zeile daneben beide Sollwerte, `SOLL 6.00V  GRENZE 2.00A`; geändert werden sie auf [SUPPLY](supply.md). Bei eingeschaltetem Ausgang zeigt die Zeile die gemessenen Volt, Ampere und Watt, und `6.00V AUS` wirkt beim Drücken. DISARM schaltet den PD mini und PROG 5V aus, egal welche Seite sie eingeschaltet hat: Die Servos an J2 und ein Empfänger an PROG 5V verlieren ihre Versorgung. Halte vor dem nächsten ARM jedes EIN wieder für 2s. Servos an einem eigenen BEC behalten ihre Versorgung. Beim Verlassen von RECEIVER geht aus, was du hier eingeschaltet hast.

| Zeile | Bedeutung |
|---|---|
| `J2: EINSCHALTEN ODER BEC` | DURCHLEITUNG ist an, ein Ausgang ist zugeordnet, und die Servoversorgung ist aus. Schalte sie ein oder speise die Servos aus einem BEC. Abgelehnt wird deswegen nichts |
| `SERVOS NUR MIT EIGENEM BEC` | dasselbe, ohne dass ein PD mini antwortet |
| `KEIN PD MINI EINGERICHTET` | der PD mini ist auf SUPPLY nicht eingeschaltet |
| `PD MINI ANTWORTET NICHT` | er ist eingeschaltet und antwortet nicht: Prüfe seinen Eingang und die Verkabelung |

Auf einem Board, dessen Programmierports keine eigene Versorgung haben, speist ein Feld, `VERSORGUNG SERVO UND EMPFÄNGER`, beide: Die Spannung muss auch für den Empfänger passen.

![Eine Versorgung für Servos und Empfänger](view:analyser-sup-off-safe-ch)

![Kein PD mini eingerichtet](view:analyser-sup-none-safe-ch-rbmod)

## KEIN SIGNAL

![Die Seite RECEIVER ohne Signal auf der Leitung](view:analyser-silent)

Das Zustandsfeld zeigt KEIN SIGNAL, solange 100ms lang kein Frame ankam und solange die Leitung nicht hört. Die Zeile unter dem Wort nennt den Grund: der IOmcu antwortet nicht, er hat keine Empfänger-Page, eine andere Page hält die Ports, der Heartbeat fehlt, der Port hat keinen Pin, oder die Leitung ist nach einem Stopp geparkt. Ein Tipp auf das Zustandsfeld fragt die Leitung nach einem Stopp oder einer Ablehnung erneut an.

![Die Leitung nach einem Stopp geparkt](view:analyser-rbmod-stopped)

![Die Leitung für einen von einer anderen Page gehaltenen Port abgelehnt](view:analyser-rbmod-held)

## Was ein gespeister Bildschirm zeigt

![Die Seite RECEIVER mit S.BUS-Frames aus dem Host-Renderer](view:analyser)

Der Host-Renderer liefert die Frames für die Bilder in diesem Abschnitt. Die Bilder zeigen, wie die Seite Daten aus einer Bytequelle darstellt.

| Bereich | Anzeige |
|---|---|
| CH01 bis CH16 | eine Spur je Kanal: etwa 2,8s Verlauf bei 71 Frames je Sekunde, 200 Werte, ein Balken für den aktuellen Wert und der Wert in us; bei S.BUS steht der Zählwert des Empfängers darunter |
| Zustandsblock | KEIN SIGNAL, FRAME LOST, FAILSAFE oder LIVE, mit einer Zeile darunter |
| BUS | `S.BUS`, `SUMD`, `CRSF`, `EX125`, `EX250` oder `PPM`; bei AUTO steht `TESTE` und `AUTO` vor dem Namen; bei S.BUS folgt die Skala (`S.BUS FUTABA`) |
| LEITUNG | Bytes mit Paritäts- oder Framing-Fehler, auf der Leitung verlorene Bytes und Records, die der IOmcu nicht halten konnte, seit dem Öffnen der Leitung; keiner davon schaltet einen Ausgang ab |
| RATE | Frames pro Sekunde, in Hz: die Frames eines Fensters von mindestens 1000ms geteilt durch seine Länge; `---` in der ersten Sekunde und nach einer Stille |
| FRAMES, RESYNC, BAD TAIL | dekodierte Frames, Neusynchronisierungen, Frames mit einem Abschluss, den der Decoder ablehnt (BAD CRC bei SUMD, CRSF und EX Bus: Frames mit falschem CRC; BAD SLOT bei PPM: Frames mit einem Slot oder einer Kanalzahl, die die Regeln ablehnen) |
| DIGITAL | nur S.BUS: CH17 und CH18 als Leuchten: Der Punkt leuchtet, solange der Kanal gesetzt ist. Die Leuchten reagieren nicht auf Antippen. |
| RSSI, LQ, SNR | nur CRSF, an der Stelle von DIGITAL: die Uplink-Signalstärke in dBm, die Linkqualität in % und der Rauschabstand in dB; `---`, wenn innerhalb von 3s keiner kam |

Ein Störimpuls ist eine Spitze in einer Spur. Ein Aussetzer ist eine Linie über die Höhe der Spur in allen sechzehn Spuren beim selben Wert; die Spur ist auf beiden Seiten unterbrochen. Bei KEIN SIGNAL bleiben die letzten Werte in der blassen Farbe stehen.

| Zustand | Zeile | Bedeutung |
|---|---|---|
| LIVE | `Signal vom Sender empfangen.` | Frames kommen an; die Werte sind gültig |
| LIVE | `Frames fehlen. IOmcu aktualisieren.` | Die Werte sind gültig, aber ein IOmcu vor Link 4.59 kommt mit diesem SUMD- oder CRSF-Empfänger nicht mit. Aktualisiere den IOmcu. |
| FRAME LOST | `Ein fehlerhafter Frame wurde empfangen.` | Der Frame kam nicht unversehrt an. Häufige Fehler am Prüfstand deuten auf die Verdrahtung hin. |
| FAILSAFE | `Dies sind Ersatzwerte.` | Der Empfänger hat die Verbindung zum Sender verloren und sendet seine Failsafe-Werte. |
| KEIN SIGNAL | `Kein Signal: Prüfe Kabel und Empfänger.` | Kein Frame kommt an. Prüfe die Versorgung des Empfängers, die Verdrahtung und den Pin. |

![Ein Empfänger im Failsafe: jede Spur rot](view:analyser-failsafe)

Im Zustand FAILSAFE ist jede Spur rot. Der Empfänger sendet sechzehn formal gültige Ersatzwerte anstelle der Senderbefehle. Behandle FAILSAFE als Stopp, nicht als sechzehn gültige Kanäle.

## S.BUS-Skala

Empfänger unterscheiden sich darin, welcher Zählwert welche Pulsbreite ist. Solange der Bus S.BUS ist, hat die Busliste eine zweite Spalte mit FUTABA, FRSKY und RADIOLINK; ein Tipp auf eine Zeile setzt die Skala und schließt die Liste.

![Die Busliste von S.BUS mit der Skalenspalte](view:analyser-sbus-scale)

| Skala | Bezug | Steigung |
|---|---|---|
| FUTABA (Vorgabe) | 1024 ist 1500us | 0,625us je Zähler |
| FRSKY (EdgeTX) | 992 ist 1500us | 0,625us je Zähler |
| RADIOLINK | 171 ist 988us | 0,601us je Zähler |

Der Zählwert, den eine Spur unter ihrem Puls zeigt, ist der des Empfängers. Ein Sender bei -100%, 0% und +100% gibt 205, 1024 und 1841 an einem Graupner GR-16, 171, 1023 und 1874 an einem Radiolink R8XM hinter einem MULTI-RadLink-Modul und 172, 992 und 1811 nach der FrSky-Konvention. Eine Skala gilt ab dem nächsten Frame. Bei einem IOmcu ab Link 4.56 decodiert auch RX>PWM in dieser Skala, genommen beim Einschalten von DURCHLEITUNG: eine Änderung der Skala, während sie an ist, schaltet sie aus (`SKALA GEÄNDERT: NEU TIPPEN`). Die S.BUS-Ausgabe hat eine eigene Zeile, S.BUS-SKALA, auf der SERVO-Liste. Ein älterer IOmcu nutzt für beides FUTABA, und die Fußzeile sagt `NUR FUTABA: AKTUALISIERE IOMCU`.

## ROHDATEN

ROHDATEN zeigt den neuesten Frame, den das Panel hält, als hexadezimale Bytes, 8 je Zeile, bis zu 72 Bytes. Kopf- und Abschlussbyte erscheinen in der Akzentfarbe. Darunter stehen vier Zeilen:

- Die Bytezahl und die Framelücke, `25 Bytes; der Decoder beendet einen Frame nach 2000us Stille`. Die Lücke ist die Konstante des Protokolls, keine Messung an deinem Empfänger: 2000us bei S.BUS, 1000us bei SUMD.
- RESYNC und BAD TAIL, die Zähler des Decoders.
- PARITY, FRAMING, LOST und DROPPED, die Teile von LEITUNG: PARITY zählt Bytes mit falschem Paritätsbit, FRAMING Bytes mit niedrigem Stoppbit, LOST Verluste auf der Leitung (ein Ereignis, kein Byte) und DROPPED Records, die der IOmcu nicht halten konnte.
- BYTES und BURSTS, was die Leitung empfangen hat.

Jeder Zähler hält bei 65535 an, außer BYTES, und zeigt `---`, solange die Leitung nicht hört. Mit KANÄLE, ROHDATEN und ZUORDNEN wechselst du die linke Ansicht.

Bei PPM listet ROHDATEN Breiten statt Bytes: den Sync-Slot, die Mark und ihre Polarität (positiv, wenn die Mark hoch ist), danach einen Eintrag je Slot, `CH01 1500us`, 8 je Spalte. Die Zeile unter der Liste nennt die Kanalzahl und die Framelänge, `16 Kanäle, Frame 30000us`. Die Decoderzeile zeigt RESYNC und BAD SLOT.

![ROHDATEN bei PPM, 16 Kanäle](view:analyser-raw-ppm16)

## Verwandte Seiten

- [Menü](overview.md): die Marke SIMULIERT.
- [Empfängerbusse](https://github.com/subtilitas/rcbench/blob/main/docs/Receivers-de.md): die S.BUS-, SUMD-, CRSF-, EX-Bus- und PPM-Frames und die Regeln des Decoders.
