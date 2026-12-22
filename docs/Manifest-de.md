# Worum es geht

<sub>[English](Manifest.md) · **Deutsch**</sub>

Der Prüfstand steuert Komponenten eines RC-Systems (Radio Control,
Funkfernsteuerung) an und misst sie: Motor und ESC (Electronic Speed
Controller, Motorregler), Servos und Empfängerbusse. Weitere Aufgaben sind
das Auswuchten von Propellern und die Beurteilung des Akkuzustands. Diese
Seite beschreibt die ursprünglichen Anforderungen und ihre Umsetzung.

## Anforderungen

Die ursprüngliche Anforderungsliste:

> - Eingang für externe Stromsensoren (I²C)
> - ESC-Programmierer für das, was geht — im Moment AM32 und BLHeli garantiert,
>   YGE mal anfragen oder über EX-Bus einfach machen
> - Wuchten von Systemen über Beschleunigungssensor und Positionssensor
> - Unterstützung Reglerprogrammierung, soweit es geht
> - Servo-Tester mit allem und scharf: SBUS und andere Protokolle
> - Servo-Programmierung, wenn mir jemand Programmiergeräte ausleiht und das
>   Reverse Engineering klappt, respektive über EX-Bus
> - Logviewer für diverse Formate

## Umsetzung

| Anforderung | Umsetzung |
| --- | --- |
| Externe Stromsensoren über I²C (Inter-Integrated Circuit) | Am Sensorbus des IOmcu, vorgegeben GPIO 16 und GPIO 17: ein INA228 im Leistungspfad des ESC und bis zu vier INA3221 mit je 3 Kanälen ([Die INA3221-Map und ihre Fenster](LinkSensors-de.md)). Ein kabelloses Leistungsmodul liest ebenfalls einen INA228 ([Die Sensormodule](Nodes-de.md)) |
| ESC-Programmierer (ESCs mit AM32- und BLHeli_S-Firmware gefordert) | AM32, Bluejay, BLHeli_S und ESCape32 über die Signalleitung auf einer PIO-State-Machine (PIO: Programmable Input/Output) ([ESC-Signalleitung](EscWire-de.md)); YGE-ESCs über das Telemetriekabel ([YGE-ESC-Programmierung](YgeProgramming-de.md)); andere ESCs über ihr Gasknüppel-Menü ([Stick-Programmierung](StickProgramming-de.md)) |
| Auswuchten mit Beschleunigungs- und Indexsensor | Beide Sensoren am Auswuchtmodul, einem eigenen Board mit ESP32-C6, das alle 250ms einen Bericht über Bluetooth LE sendet ([Das Auswuchtmodul](Nodes-de.md#das-auswuchtmodul), [Auswuchten](Balance-de.md)) |
| Servotester mit S.BUS und weiteren Protokollen | PWM-Ausgänge (PWM: Pulsweitenmodulation) in Hardware; ein PIO-Programm je serielles Protokoll |
| Servoprogrammierung | Servos von KST und Chaservo: eine Servoprogrammierung auf der Seite SERVO mit Backup, Grenzprüfungen und 2s Halten vor jedem Schreiben, über den Programmierport des IOmcu ([Servoprogrammierung](ServoProgrammer-de.md)). Servos von Hitec, klassisch HS-5xxx und HS-7xxx und die D-Serie: eine Servoprogrammierung auf der Seite SERVO, die Einstellungen ausliest, sichert und schreibt ([Servoprogrammierung für Hitec-Servos](HitecProgrammer-de.md), [Der Programmierport für Servos von Hitec](LinkHitec-de.md)) |
| Logviewer für mehrere Formate | `shared/logfile`: ein CSV-Leser (Comma-Separated Values), der Dezimalkomma oder Dezimalpunkt, eine Einheitenzeile und Zeilen unterschiedlicher Länge akzeptiert |

Der Stand jeder Anforderung steht in [STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).

## Nicht geplant

- **Konfiguration über JETI EX Bus.** Die EX-Bus-Spezifikation beschränkt
  Remote Configuration auf JETI-Produkte und dokumentiert sie nicht. Die
  EX-Bus-Unterstützung umfasst Kanalwerte und Telemetrie.
- **Parameter von ESCs mit BLHeli_32-Firmware.** Die zum Lesen nötigen Informationen sind nicht
  veröffentlicht; eine Anfrage an den Rechteinhaber wurde im August 2026
  abgelehnt. [Details](BLHeli32-de.md).

## Lizenzregel

Jedes Protokoll wird anhand seiner veröffentlichten Spezifikation
implementiert. Fehlt eine solche Spezifikation, dienen Mitschnitte der
Signalleitung an eigener Hardware des Projekts als Grundlage. Das betrifft
das Programmierprotokoll von KST- und Chaservo-Servos.
Die meisten offenen Implementierungen dieser Protokolle stehen unter GPL (GNU
General Public License) oder AGPL (GNU Affero General Public License), was mit
der MIT-Lizenz (MIT: Massachusetts Institute of Technology) dieses
Repositories unvereinbar ist. Ein Protokoll ohne veröffentlichte Spezifikation
und ohne Mitschnitt seiner Leitung wird nicht implementiert.
