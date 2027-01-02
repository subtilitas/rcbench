# Mit einem Sensor aus dem Modell messen

<sub>[English](FirstBusSensor.md) · **Deutsch**</sub>

Wie viel Strom zieht mein Motor? Viele RC-Modelle haben dafür schon einen Sensor
zwischen Akku und Motorregler. Die RCbench liest ihn aus: Sie zeigt Strom,
Spannung und Leistung und schreibt Strom und Spannung in die Messung. Einstellen
kannst du, an welchem Platz der Sensor steckt. Du brauchst einen Sensor für FrSky
S.Port, zum Beispiel FAS40 ADV oder UniSens-E.

![Akku, Sensor und Motorregler in einer Reihe. Vom Sensor führen 3 Kabel zum Programmierport (J1), Platz 1 ganz links: Impuls oben, + in der Mitte, Minus unten](img/de/first-bus-sensor-plug.png)

## Anschließen

**Die Spannung:** Am Programmierport (J1) liegen 5V an, aber erst, wenn du sie
einschaltest. Der + am Stecker ist nur für einen Sensor, der keine eigene
Versorgung hat. Was deiner braucht, steht in seiner Anleitung.

1. **Alles aus:** Der Akku ist abgesteckt.
2. **Strom:** Stecke den Sensor zwischen Akku und Motorregler, wie im Modell.
3. **Daten:** Stecke das dünne Kabel S.Port an den Programmierport (J1), von vorn
   gesehen der rechte, auf den Platz ganz links. Das Signal kommt nach oben, Minus
   nach unten. Nur beim älteren Carrier V1 ist es
   [umgekehrt](Carrier-de.md#die-stecker-j1-und-j2).

## Einstellen

Ein Sensor für mehrere Marken muss auf FrSky stehen. Das stellst du am Sensor ein,
seine Anleitung zeigt es.

![Der Weg in 6 Schritten: SETUP, SENSORS, BUS-SENSOR, EIN, Port J1-1, PROG 5V EIN](img/de/first-bus-sensor-way.png)

1. Schalte die RCbench ein und tippe auf der Startseite auf SETUP.
2. Tippe auf SENSORS.
3. Ziehe die Liste links nach oben und tippe auf BUS-SENSOR.
4. **Bus-Sensor:** Stelle mit `>` auf EIN.
5. **Port:** Tippe darauf und wähle J1-1.
6. **Port-5V:** Hat dein Sensor keine eigene Versorgung, halte PROG 5V EIN
   2 Sekunden. Sonst lass es aus.

Die RCbench sucht dann von selbst, das dauert unter einer Sekunde. Danach steht links
der Messwert in Grün. Tippe unten rechts auf SPEICHERN, dann ist alles beim nächsten
Mal noch da.

![Hat der Sensor Spannung? Nein: Akku anstecken oder PROG 5V EIN 2 Sekunden halten. Steht er auf FrSky? Nein: am Sensor umstellen. Steht links ein Messwert in Grün? Nein: Stecker prüfen, Impuls oben, dann Suchen antippen. Ja: SPEICHERN antippen](img/de/first-bus-sensor-check.png)

Ob der Sensor Spannung hat, zeigt bei vielen eine kleine Lampe am Sensor.

## Beispiel: Wie viel Strom zieht der Propeller?

Du willst wissen, ob ein größerer Propeller deinen Motorregler überlastet. Auf dem
Motorregler steht, wie viel Ampere (A) er aushält. Der Motor ist schon
[angeschlossen und eingestellt](FirstMotor-de.md).

Der Sensor ist zum Ansehen da. **Er schaltet nichts ab**, wenn der Strom zu hoch
wird. Darauf achtest du selbst.

1. Stecke den Akku an. Bei BUS-SENSOR steht links seine Spannung, zum Beispiel
   23.28V, und fast kein Strom.
2. Tippe auf SETUP oben links, bis die Startseite kommt, dann auf MOTOR & ESC.
3. Tippe auf TABELLE. Rechts unten steht BUS-SENSOR mit Spannung und Strom.
4. Lass den Motor laufen, wie in [Motor anschließen und testen](FirstMotor-de.md)
   gezeigt. Gib langsam mehr Gas.
5. Lies den Strom ab. Steigt er über den Wert auf dem Motorregler, nimm das Gas weg:
   Der Propeller ist zu groß.
6. Schalte den Motor aus. Unter LOGS findest du die Messung mit dem ganzen Verlauf.

## Erweiterungen

### Mehrere Sensoren an einem Kabel

An einem S.Port-Kabel können mehrere Sensoren hängen. Dann steht links
`2 GEFUNDEN: WÄHLE`. Tippe auf Sensor und wähle die Nummer. Welche Nummer dein
Sensor hat, steht in seiner Anleitung; ein UniSens-E hat ab Werk die 20.

### Wie schnell misst der Sensor?

Ziehe die Zeilen nach oben. Bei Neuer Wert alle steht, in welchem Abstand ein neuer
Wert kommt. Kurze Stromspitzen zwischen zwei Werten zeigt der Sensor nicht.

### Die Messung am Computer ansehen

In der CSV-Datei stehen Spannung und Strom in eigenen Spalten:
[Gespeicherte Messungen ansehen](FirstLogs-de.md).

## Etwas klappt nicht?

- **Die 5V sind nach STOP aus.** Halte STOP 2 Sekunden und schalte PROG 5V wieder
  ein. Ein Sensor mit eigener Versorgung meldet sich dann von selbst.
- **Auf der Seite steht links `PORTS BELEGT`.** RECEIVER oder eine Seite, die Servos einstellt,
  benutzt die Programmierports. Verlasse diese Seite.

Alle Einzelheiten: [SENSORS: der Bus-Sensor](Screens-setup-de.md#sensors-der-bus-sensor).
