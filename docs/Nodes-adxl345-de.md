# Das ADXL345-Auswuchtmodul

<sub>[English](Nodes-adxl345.md) · **Deutsch**</sub>

Das ist die einfachere Bauform des Auswuchtmoduls zum Selbstbauen. Sie misst nur die
Vibration und braucht keinen Strich auf der Motorglocke. Dafür läuft der Motor zum
Auswuchten öfter: 3 Läufe bei zwei Blättern, sonst 4.

Verbinden und auswuchten: [Auswuchten](Balance-de.md). Wähle dort 3 LÄUFE oder
4 LÄUFE statt 2 LÄUFE. Zum Bauen brauchst du einen Lötkolben und die Teile in der
ersten Tabelle.

## Genauer

Das ADXL345-Modul ist das Auswuchtmodul mit einem Breakout ADXL345 an SPI
(Serial Peripheral Interface) und sonst nichts: kein TCRT5000, kein Index.
Es läuft mit dem Image des Auswuchtmoduls. Beim Start liest das Image
DEVID des ADXL345 über SPI; 0xE5 startet diesen Pfad, alles andere den
analogen Pfad aus [Die Sensormodule](Nodes-de.md). Sein Bericht ist derselbe `RCNODE_T_BAL_REPORT`, immer
mit `RCNODE_BF_NO_INDEX`: die Amplitude von 1x, keine Phase. Ausgewuchtet
wird ohne Index: 3 LÄUFE für einen Zweiblattpropeller ([Auswuchten](Balance-de.md)),
4 LÄUFE für jeden Rotor.

| Teil | Zweck |
| --- | --- |
| Waveshare ESP32-C6-Zero | wie beim Leistungsmodul |
| Modul GERUI CD42, eine 1S-LiPo-Zelle, 2 × 200kΩ und 1 × 100nF | wie beim Leistungsmodul: Versorgung und Akku-Spannungsteiler an GPIO3; der USB-C-Ladedraht von USB-VBUS zu CD42 VIN wie beim Auswuchtmodul ([Das Auswuchtmodul](Nodes-de.md#das-auswuchtmodul)) |
| Breakout ADXL345 (Analog Devices), GY-291 oder ähnlich, mit CS und SDO am Steckverbinder | die Vibration; X wird genutzt |

| ESP32-C6-Zero | GY-291 | ADXL345 |
| --- | --- | --- |
| 3V3 | VCC | die Versorgung |
| GND | GND | |
| GPIO22 | CS | Chip Select, aktiv low |
| GPIO18 | SCL | SCLK |
| GPIO19 | SDA | SDI, MOSI des Moduls |
| GPIO21 | SDO | SDO, MISO des Moduls; der Pull-up des Pads hält ihn high |
| GPIO14 | INT1 | die Watermark des FIFO (First-in-first-out-Puffer) |
| nicht verbunden | INT2 | |

Der Bus läuft mit 2MHz, dem kleinsten SPI-Takt, den das Datenblatt
(Rev. G) für die Rate 3.200Hz nennt; der Baustein erlaubt bis 5MHz bei
100pF (Tabelle 9). Die Leitung ist bis 50cm Twisted-Pair-Ethernetkabel
(Cat 5e oder besser, etwa 50pF je Meter), die Paare:

| Paar | Adern |
| --- | --- |
| 1 | SCL (SCLK) und GND |
| 2 | SDO und GND |
| 3 | SDA (SDI) und CS |
| 4 | INT1 und VCC |

Jede Takt- und Datenausgangsader ist mit einer Masse verdrillt. Keiner
dieser Pins wird vom analogen Modul benutzt, die Abfrage treibt also
nichts von dessen Verdrahtung; GPIO22, GPIO18, GPIO19 und GPIO21 werden
wieder Eingänge, wenn nichts antwortet. Ein GY-291 trägt einen Regler von
VCC zum Baustein; an 3V3 liegt die Versorgung des Bausteins um den
Spannungsabfall des Reglers unter 3,3V, der nicht gemessen ist. Der ADXL345
nimmt 2,0V bis 3,6V.

Anordnung: das Breakout flach auf einem steifen Teil nahe am Lager, X in
der Ebene der Halterung und quer zur Welle, wie die Achse des analogen
Moduls.

| Stufe | Wert |
| --- | --- |
| Rate | 3.200Hz, Bandbreite 1.600Hz (Rev. G, Tabelle 7); über I2C (Inter-Integrated Circuit) erlaubt der Baustein 800Hz bei 400kHz, deshalb nutzt das Modul SPI |
| Skala | 3,9mg je Wert, 3,5 bis 4,3mg (Rev. G, Tabelle 1), volle Auflösung bei ±16g; bei 3.200Hz ist das niedrigste Bit immer 0: Stufen von 7,8mg |
| Rauschen | 0,75 Werte rms bei 100Hz, etwa √2 mehr je Verdopplung der Rate (Rev. G, „Noise Performance“): etwa 16mg rms bei 3.200Hz |
| FIFO | Stream-Modus, Watermark 16 Samples (5ms) an INT1; 16 weitere Samples (5ms), bevor der FIFO überschreibt |
| Takt | der eigene des Bausteins; Rev. G nennt keine Toleranz. Das Modul versieht jede Watermark mit einem Zeitstempel von esp_timer und misst die Rate über bis zu 128 Watermarks (640ms) |
| 1x | ein Spektrum aus 2.048 Samples (640ms, 1,5625Hz je Bin) alle 250ms: innerhalb ±8% der Drehzahl des Panels, wenn das Panel eine sendet, sonst 10Hz bis 640Hz; der Demodulator von shared/vibe im Modus ohne Index bei dieser Frequenz |
| Drehzahlbereich | mindestens 5 Samples je Umdrehung: bis 38.400rpm |
| Bericht | alle 800 Samples, 250ms im Takt des Bausteins; Drehzahl im Takt des Moduls |
| Speicher | der Zustand des Pfads, 56.008 Bytes statischer RAM: der Demodulator, Tabellen und Arbeitsspeicher des Spektrums, 2 × 2.048 Samples |

Ohne Spitze im Spektrum und ohne Drehzahl vom Panel ist keine Frequenz
bekannt: Der Bericht trägt kein `RCNODE_BF_VALID`, und seine Amplituden
lesen 0 (`KEIN INDEX` auf dem Panel). Dasselbe gilt mit
`RCNODE_BF_AMBIG`, wenn zwei Spitzen die Harmonische der jeweils anderen
sind (siehe Aktuelle Einschränkungen).

**Selbsttest.** Beim Start nimmt das Modul den Mittelwert aus 32 Samples
mit ausgeschaltetem und eingeschaltetem Selbsttest des Bausteins und
vergleicht die Änderung mit den Grenzen aus Rev. G (Tabelle 15, mit
Tabelle 14 skaliert für jede Versorgung von 2,0V bis 3,6V). Die Konsolenzeile
nennt das Ergebnis; ein Rotor, der beim Start dreht, kann ihn scheitern
lassen. Die Messung läuft in jedem Fall.

**STATUS.** Wie beim analogen Modul: der Zustand des Sensors aus dem
Gleichanteil des Berichts (innerhalb ±2g um 0 setzt `RCNODE_BF_DC_OK`),
`RCNODE_SENSOR_REFUSED`, wenn die Einrichtung oder der Interrupt nicht
startet, `RCNODE_SENSOR_OFFLINE`, wenn 100ms lang keine Watermark kommt
und DEVID falsch liest. `errors` zählt einen vollen FIFO, der Samples
überschrieb, und einen Zeitstempel einer Watermark abseits der Geraden des
Takts; jedes startet den Pfad neu (`resets`) und verliert den offenen
Bericht.

**Schlaf.** Die Task hält an, und der Baustein geht in Standby: 0,1µA
(Rev. G, Tabelle 1).

Die Konsolenzeile eines ADXL345-Moduls:

```text
I (5123) node: bal 4 rep/s, adxl 3200/s, odr 3199.981Hz, 8420rpm, peak 4810, 1x 412mg, 2x 38mg, blade 120mg (2), rms 530mg, panel 8400rpm, flags 0x01d1, self-test pass; link up -58dBm, sub 1, bat 3.92V, errors 0, resets 0, dropped 0
```

| Feld | Bedeutung |
| --- | --- |
| `adxl` | Samples der letzten Sekunde |
| `odr` | die gemessene Rate des Bausteins |
| die Drehzahl | die Drehzahl des letzten Berichts |
| `peak` | die Leistung der Spitze der letzten Suche über dem Median des Bands; 0, wenn keine 20 erreichte |
| `panel` | die Drehzahl, die das Panel sandte, 0 keine |
| `self-test` | `pass`, `fail` oder `not run` |

## Aktuelle Einschränkungen

- Ohne Drehzahl vom Panel kann eine gefaltete Blattfrequenz die 1x
  spiegeln: Die Blattfrequenz b·f faltet sich an 1.600Hz auf g im Band,
  und die Blattfrequenz oder die 2x von g faltet sich zurück auf f. Dann
  ist jede Linie die Harmonische der anderen, und das Spektrum kann die 1x
  nicht bestimmen. Das Modul meldet dann keine Frequenz und setzt
  `RCNODE_BF_AMBIG` (0x1000), und das Panel zeigt `DREHZAHL NÖTIG`; eine
  Drehzahl vom Panel, eingetippt oder vom
  ESC (Electronic Speed Controller), entscheidet. Die Bedingung braucht 5
  Blätter oder mehr und trifft auf 0,3% bis 0,6% des Bereichs von 600 bis
  38.400rpm zu, in Fenstern von 10rpm bis 40rpm Breite. Beispiel: 6 Blätter
  bei 25.945rpm, die 1x bei 432,4Hz, die Blattfrequenz gefaltet auf
  605,5Hz.
- Rate, Rauschen, Interrupt-Latenz und der 2MHz-Bus über eine 50cm-Leitung zu einem GY-291 sind
  am ADXL345-Modul nicht gemessen; die Werte oben stammen aus dem
  Datenblatt und den Host-Tests. Die Gruppenlaufzeit des ADXL345 steht
  nicht im Datenblatt; eine konstante Laufzeit wirkt nicht auf 3 LÄUFE oder
  4 LÄUFE, die Amplituden nutzen.
