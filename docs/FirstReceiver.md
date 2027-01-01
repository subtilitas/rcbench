# Connect and check a receiver

<sub>**English** · [Deutsch](FirstReceiver-de.md)</sub>

What does my receiver put out? On the RECEIVER page you see all channels that arrive
from the transmitter. You move a stick and see which channel moves. You can set which
signal your receiver puts out and which place it is plugged into. You need a receiver
that is bound to your transmitter, and a cable.

![The way of the signal: from the transmitter by radio to the receiver, from its output S.BUS over 3 wires to the programming port (J1), place 1 far left. Signal on top, + in the middle, minus at the bottom](img/first-receiver-path.png)

## Connect

**The right output of the receiver:** this page describes S.BUS. That is an output
that sends all channels over a single cable.

- Does the receiver read S.BUS, SBUS or SB? Then take this output.
- On some receivers you first switch an output to S.BUS, on the receiver or in the
  menu of the transmitter. The manual of the receiver says so.
- Does it read SUMD, CRSF, EX Bus or PPM? That works too:
  [Another signal](#another-signal).
- Are there only numbers like 1, 2, 3? Those are outputs for one servo each. RECEIVER
  does not show them.

**The cable:** both ends have a plug like the one of a servo. A normal extension
cable does not fit, it has pins at one end.

**The voltage:** the RCbench supplies the receiver with 5V. Check in the data sheet
whether it takes them. **No battery and no ESC (motor controller) may be plugged into
the receiver.**

![The plug on place 1: signal on top, + in the middle, minus at the bottom](img/first-servo-pins.png)

1. **On the receiver:** plug the cable onto the output S.BUS. The print on the
   receiver shows where signal, + and minus are.
2. **On the RCbench:** plug the other end into the programming port (J1), the right
   one seen from the front, on the place at the far left. The signal wire goes on
   top, minus to the bottom. There is no voltage there yet. Only on the older carrier
   V1 it is [the other way round](Carrier.md#connectors-j1-and-j2).

## Set up

![The way in 4 steps: RECEIVER on the start page, S.BUS, J1-1, PROG 5V ON](img/first-receiver-set.png)

1. Switch the RCbench on and tap RECEIVER on the start page.
2. **Signal:** the first field at the top must read S.BUS. If it reads something
   else, tap it and choose S.BUS.
3. **Place:** the field beside it must read J1-1 PROG PORT. That is the place at the
   far left.

The RCbench remembers both by itself. It is right that NO SIGNAL still stands on the
right: the receiver has no voltage yet.

## Example: Which stick moves which channel?

1. Switch the transmitter on.
2. **Switch the receiver on:** hold PROG 5V ON for 2 seconds. The programming port
   then has 5V. Most receivers light a lamp.
3. ![RECEIVER with a signal: 1 LIVE, 2 the line of a channel, 3 the bar](img/first-receiver-live.png)

   **Wait:** the top right soon reads LIVE in green. The signal of the transmitter
   arrives. The button at the bottom then reads PROG 5V OFF, in the picture it still
   reads ON.
4. **Move a stick:** move one stick only, slowly back and forth. On one channel, for
   example CH02, the line and the small bar move along. CH02 means channel 2. This
   way you find every stick and every switch.
5. **Read the value:** the upper number beside the bar is the length of the pulse in
   µs (millionths of a second). In the middle it is about 1500.
6. **Switch the transmitter off:** this shows what your receiver does in the model
   when the signal is lost. Mostly it reads FAILSAFE, and the channels show the
   values that are set for this case. With some receivers it reads NO SIGNAL. If it
   still reads LIVE, the receiver holds the last values and does not report the loss.
7. **Tidy up:** tap PROG 5V OFF and unplug the receiver. The 5V go off too when you
   leave the page.

![Three fields: NO SIGNAL, LIVE and FAILSAFE, a sentence below each](img/first-receiver-states.png)

- **NO SIGNAL:** nothing arrives from the receiver.
- **FAILSAFE:** the receiver runs but does not hear the transmitter. It sends
  fallback values.

If you pressed STOP, the 5V are off. Hold STOP for 2 seconds, switch PROG 5V on again
and tap the field NO SIGNAL.

**Practise in the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) you
can choose signal and place. There is no receiver there, so it stays at NO SIGNAL.
Instead of PROG 5V ON only the button 6.00V ON stands at the bottom.

## Extensions

### Another signal

SUMD comes from Graupner, CRSF from Crossfire and ExpressLRS, EX Bus from Jeti. PPM is
an older signal, it also carries all channels over one cable. All are plugged in the
same way.

1. Tap S.BUS at the top and choose AUTO. The RCbench then searches by itself, one
   round takes about 4 seconds.
2. BUS on the right reads what it found, for example AUTO SUMD.

CRSF, EX Bus and PPM do not report a FAILSAFE. Without the transmitter it reads NO
SIGNAL, or LIVE with the fallback values. More on that:
[Receiver buses](Receivers.md#support).

**Outputs for one servo each:** to check one, plug a servo in there.

### Move servos with the transmitter

The receiver then moves servos on the servo port (J2), as in the model. The servo port
must be [prepared](FirstServo.md#prepare-once) for it. Example: channel 2 moves the
servo on J2-1.

1. Set the voltage your servo takes on SUPPLY. Plug the servo into J2-1, far left.
2. Tap MAPPING on RECEIVER, then the field of J2-1. Choose CH 2.
3. Hold PROG 5V ON at the bottom for 2 seconds, then the button with your voltage to
   the right of it, for example 6.00V ON. Wait for LIVE.
4. Tap PASS-THROUGH ON. Then hold ARM (switch on) for 2 seconds. The servo follows the
   stick.
5. Tap DISARM (switch off). Both voltages are off with that.

All about it: [Receiver to PWM outputs](Receivers.md#receiver-to-pwm-outputs)

### For finding faults

- **RATE** says how many times a second the receiver sends all channels. Such a packet
  is called a frame.
- **FRAMES** counts the packets. **BAD TAIL** counts the damaged ones and should stay
  at 0.
- **RAW DATA** shows what exactly arrives on the wire.
  [RAW DATA](Receivers.md#raw-data)

**Something does not work?**

- It stays at NO SIGNAL:
  [RECEIVER shows NO SIGNAL](Problems.md#receiver-shows-no-signal).
- PROG 5V does not switch on or fails:
  [PROG 5V is missing](Problems.md#the-alert-band-says-that-prog-5v-is-missing-lost-or-not-confirmed).
