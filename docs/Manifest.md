# What this is for

<sub>**English** · [Deutsch](Manifest-de.md)</sub>

The bench drives and measures components of an RC (radio control) system:
motor and ESC (electronic speed controller), servos and receiver buses. It
also covers propeller balance and battery condition. This page lists the
original requirements and their implementation.

## Requirements

The original requirement list, in German:

> - Eingang für externe Stromsensoren (I²C)
> - ESC-Programmierer für das, was geht — im Moment AM32 und BLHeli garantiert,
>   YGE mal anfragen oder über EX-Bus einfach machen
> - Wuchten von Systemen über Beschleunigungssensor und Positionssensor
> - Unterstützung Reglerprogrammierung, soweit es geht
> - Servo-Tester mit allem und scharf: SBUS und andere Protokolle
> - Servo-Programmierung, wenn mir jemand Programmiergeräte ausleiht und das
>   Reverse Engineering klappt, respektive über EX-Bus
> - Logviewer für diverse Formate

## Implementation

| Requirement | Implementation |
| --- | --- |
| External current sensors over I²C (Inter-Integrated Circuit) | On the IOmcu's sensor bus, GPIO 16 and GPIO 17 by default: an INA228 in the ESC's power path and up to four INA3221 with 3 channels each ([The INA3221 map and windows](LinkSensors.md)). A wireless power node reads an INA228 as well ([The sensor nodes](Nodes.md)) |
| ESC programmer (ESCs with AM32 and BLHeli_S firmware required) | AM32, Bluejay, BLHeli_S and ESCape32 over the signal wire on a PIO (programmable input/output) state machine ([ESC signal wire](EscWire.md)); YGE ESCs over the telemetry wire ([YGE ESC programming](YgeProgramming.md)); other ESCs through their throttle-stick menu ([Stick programming](StickProgramming.md)) |
| Balancing with accelerometer and index sensor | Both sensors on the balance node, a separate ESP32-C6 board that sends a report over Bluetooth LE every 250ms ([The balance node](Nodes.md#the-balance-node), [Balancing](Balance.md)) |
| Servo tester with S.BUS and other protocols | Hardware PWM (pulse-width modulation) outputs; one PIO program per serial protocol |
| Servo programming | KST and Chaservo servos: a programmer on the SERVO screen with backup, limit checks and a 2s hold on every write, over the IOmcu's programming port ([Servo programmer](ServoProgrammer.md)). Hitec servos, classic HS-5xxx and HS-7xxx and the D series: a programmer on the SERVO screen that reads, backs up and writes settings ([Servo programmer for Hitec servos](HitecProgrammer.md), [The programming port for Hitec servos](LinkHitec.md)) |
| Log viewer for several formats | `shared/logfile`: a CSV (comma-separated values) reader that accepts decimal comma or point, a units row and ragged rows |

The state of each requirement is in [STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).

## Not planned

- **Configuration over JETI EX Bus.** The EX Bus specification restricts remote
  configuration to JETI products and does not document it. EX Bus support
  covers channel values and telemetry.
- **Parameters of ESCs with BLHeli_32 firmware.** The information needed to read them is not
  published; a request to the rights holder was declined in August 2026.
  [Details](BLHeli32.md).

## Licensing rule

Every protocol is implemented from its published specification or, where
none is published, from captures of the wire on hardware the project owns:
the programming protocol of KST and Chaservo servos is the one case. Most open
implementations of these protocols are GPL (GNU General Public License) or AGPL
(GNU Affero General Public License), which is incompatible with this
repository's MIT (Massachusetts Institute of Technology) licence. A protocol
without a published specification and without a capture of its wire is not
implemented.
