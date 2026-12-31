# Die Status-LED des C6-Zero-Moduls

<sub>[English](Nodes-led.md) · **Deutsch**</sub>

Die kleinen Module ohne Bildschirm haben eine Leuchte. Sie sagt dir, ob das Modul mit
dem Panel verbunden ist:

| Leuchte | Bedeutung | Was du tust |
| --- | --- | --- |
| blinkt blau, alle 2s | wartet auf das Panel | schalte das Panel ein; beim ersten Mal [verbinden](Nodes-de.md#ein-modul-mit-dem-panel-verbinden) |
| 1s lang grün | gerade verbunden | nichts |
| aus | verbunden, im Schlaf oder ausgeschaltet | zeigt das Panel keine Werte, drücke am Modul RESET |
| blinkt weiß, zweimal je Sekunde | neue Software wartet | halte am Modul BOOT 1s, um sie anzunehmen |

## Genauer

Das Leistungsmodul und das Auswuchtmodul auf dem Waveshare
ESP32-C6-Zero zeigen die Verbindung an der RGB-LED WS2812 des Boards
(GPIO8). Das Modul kann ein gebundenes Panel nicht von keinem
unterscheiden: Das Panel hält die Bindung, und das Modul sendet
Advertising, bis sich ein Central verbindet. Die LED zeigt also die
Verbindung, nicht die Bindung. Ein gebundenes Modul, dessen Panel aus
ist, blinkt blau wie ein neues.

| Vorrang | Bedingung | LED |
| --- | --- | --- |
| 1 | ein Update wartet auf die Taste BOOT (Schritt 3 von [Update über Bluetooth LE](Nodes-de.md#update-über-bluetooth-le)) | weiß, 100ms an alle 500ms, bis zu 30s |
| 2 | ein Central verbunden, die ersten 1.000ms | grün, dauernd |
| 3 | ein Central verbunden, nach 1.000ms | aus |
| 4 | kein Central, Advertising läuft | blau, 100ms an alle 2.000ms |
| 5 | kein Central, kein Advertising | aus |
| 6 | Schlaf oder aus | aus |

- Ein Blinken beginnt hell: Der erste blaue Blitz kommt sofort nach dem
  Start oder dem Ende der Verbindung.
- Das Grün kommt einmal je Verbindung. Ein Tastenfenster innerhalb
  seiner 1.000ms lässt den Rest stehen; ein späteres lässt die LED aus.
- Jeder leuchtende Kanal läuft mit 8 von 255, einem Tastverhältnis der
  PWM (Pulsweitenmodulation) von 3,1%.
- Es gibt kein Rot. STOP gibt es auf einem Messmodul nicht, und STATUS
  trägt die schwache Zelle (unter 3,5V) zum Panel, solange es verbunden
  ist. Ein rotes Blinken statt des blauen würde die Suche verdecken; ein
  zweites Blinken daneben wären zwei Muster auf einer LED.

Der Anteil der Zeit, in der die LED leuchtet: blau 5,0% (100ms von
2.000ms), weiß 20% (100ms von 500ms). Mit 3,1% Tastverhältnis nimmt das blaue
Blinken im Mittel 0,16% des vollen Stroms eines Kanals. Der volle Strom
eines Kanals auf diesem Board ist nicht gemessen, also auch der Strom der
LED in mA nicht.

Der Task `led` (`firmware/node/main/board/node_led.c`) rechnet die Regeln
(`shared/ncore/ncore_led.c`, in der Host-Suite getestet) alle 25ms mit
Priorität 1 und sendet einen Frame nur, wenn sich die Farbe ändert. Ein
Frame hat 24 Bit, 30µs auf der Leitung, gesendet vom RMT (Remote Control
Transceiver) aus einem Speicherblock von 48 Symbolen; der Schritt wartet
nicht darauf. Der Stack des Tasks hat 2.560 Bytes, beim Start vom Heap.
Die LED und der RMT-Treiber machen die Images des C6-Zero 12.000 Bytes
größer (713.024 auf 725.024 Bytes, gebaut mit ESP-IDF v6.1) und belegen
2.128 Bytes statischen RAM.

Vor einem Schlaf, einem Aus oder einem Neustart sendet das Modul einen
Frame mit allem aus, löscht den RMT-Kanal und hält GPIO8 ohne Pull über
den Deep Sleep auf Low. Der Dateneingang sieht dann ein stetiges Low. Das
Modul nutzt keinen Light Sleep (`CONFIG_PM_ENABLE` ist aus). Ein Panic,
ein Watchdog-Reset oder ein Brownout führt keinen Handler aus: Die LED
behält ihre letzte Farbe bis zum ersten Frame des nächsten Starts.

Das Board versorgt die WS2812 ohne einen Schalter, den ein GPIO steuert.
Ihr eigener Strom mit allen Kanälen auf 0 fließt, ob das Modul wach ist,
schläft oder aus ist, und ist nicht gemessen.

Die Firmware sendet die Bytes in der Reihenfolge Grün, Rot, Blau, der
der WS2812 (`NC_LED_GRB` 1 in `nc_board_c6zero.h`). Eine LED, die Rot,
Grün, Blau nimmt, zeigt Rot, wo die Tabelle Grün sagt; `NC_LED_GRB` 0
sendet diese Reihenfolge. Blau und Weiß sind in beiden Reihenfolgen
gleich.

Die anderen Modulboards steuern keine Status-LED. Die Pintabellen des
ES3C28P (Anzeigemodul, Servo Modul) und der Waveshare 1.85 und 1.69 nennen keine.
