# Measure with a sensor from a model

<sub>**English** · [Deutsch](FirstBusSensor-de.md)</sub>

How much current does my motor draw? Many RC models already have a sensor for that
between the battery and the ESC (motor controller). The RCbench reads it: it shows
current, voltage and power and writes current and voltage into the measurement. You
can set which place the sensor is plugged into. You need a sensor for FrSky S.Port,
for example FAS40 ADV or UniSens-E.

![Battery, sensor and ESC in a row. 3 wires lead from the sensor to the programming port (J1), place 1 far left: signal on top, + in the middle, minus at the bottom](img/first-bus-sensor-plug.png)

## Connect

**The voltage:** the programming port (J1) has 5V, but only once you switch them on.
The + of the plug is only for a sensor that has no supply of its own. The manual of
your sensor says what it needs.

1. **All off:** the battery is unplugged.
2. **Current:** plug the sensor in between the battery and the ESC, as in the model.
3. **Data:** plug the thin S.Port cable into the programming port (J1), the right one
   seen from the front, on the place at the far left. The signal goes on top, minus
   to the bottom. Only on the older carrier V1 it is
   [the other way round](Carrier.md#connectors-j1-and-j2).

## Set up

A sensor for several brands has to be set to FrSky. You do that on the sensor, its
manual shows how.

![The way in 6 steps: SETUP, SENSORS, BUS SENSOR, ON, port J1-1, PROG 5V ON](img/first-bus-sensor-way.png)

1. Switch the RCbench on and tap SETUP on the start page.
2. Tap SENSORS.
3. Drag the list on the left up and tap BUS SENSOR.
4. **Bus sensor:** set it to ON with `>`.
5. **Port:** tap it and choose J1-1.
6. **Port 5V:** if your sensor has no supply of its own, hold PROG 5V ON for 2 seconds.
   Otherwise leave it off.

The RCbench then searches by itself in less than a second. After that the reading
stands on the left in green. Tap SAVE at the bottom right, and all is still there next
time.

![Does the sensor have voltage? No: connect the battery or hold PROG 5V ON for 2 seconds. Is it set to FrSky? No: change it on the sensor. Is there a green reading on the left? No: check the plug, signal on top, then tap Search. Yes: tap SAVE](img/first-bus-sensor-check.png)

On many sensors a small lamp shows whether the sensor has voltage.

## Example: how much current does the propeller draw?

You want to know whether a bigger propeller overloads your ESC. The ESC says how many
amperes (A) it takes. The motor is already
[connected and set up](FirstMotor.md).

The sensor is there to look at. **It switches nothing off** when the current gets too
high. You watch that yourself.

1. Plug the battery in. On the left at BUS SENSOR you see its voltage, for example
   23.28V, and almost no current.
2. Tap SETUP at the top left until the start page comes, then MOTOR & ESC.
3. Tap TABLE. At the bottom right stands BUS SENSOR with voltage and current.
4. Run the motor as shown in [Connect and test a motor](FirstMotor.md). Give more
   throttle slowly.
5. Read the current. If it rises above the value on the ESC, take the throttle away:
   the propeller is too big.
6. Switch the motor off. In LOGS you find the measurement with the whole course.

## Extensions

### Several sensors on one cable

One S.Port cable can carry several sensors. Then the left side reads
`2 FOUND: CHOOSE ONE`. Tap Sensor and choose the number. The manual of your sensor says
which number it has; a UniSens-E has 20 from the factory.

### How fast does the sensor measure?

Drag the rows up. New value every says how far apart the values come. The sensor does
not show short current peaks between two values.

### Look at the measurement on a computer

The CSV file has voltage and current in columns of their own:
[Look at saved measurements](FirstLogs.md).

## Something does not work?

- **The 5V are off after STOP.** Hold STOP for 2 seconds and switch PROG 5V on again. A
  sensor with its own supply comes back by itself.
- **The left side reads `PORTS IN USE`.** RECEIVER or a page that sets up servos uses
  the programming ports. Leave that page.

Every detail: [SENSORS: the bus sensor](Screens-setup.md#sensors-the-bus-sensor).
