# Connect and test a motor

<sub>**English** · [Deutsch](FirstMotor-de.md)</sub>

Does my motor work? Here you run it from the panel, set the throttle and see
whether it turns smoothly and in the right direction. On the same page you can also
set up ESCs (motor controllers). You need no add-on.

![The wiring: signal and minus go from the ESC to the servo port (J2), place 2 from the left. The red wire stays free and insulated. The motor is mounted solid, without a propeller. The battery goes to the ESC last](img/first-motor-wiring.png)

**What you need:**

- the finished RCbench with its USB-C charger
- a motor, screwed firmly to a board or a motor mount, **without a propeller**
- the ESC (electronic speed controller) that suits it. The motor is already
  connected.
- the battery for the ESC. It supplies the current for the motor.

## Connect

The ESC goes to the **servo port (J2)**, the left one seen from the front. It gets
only its signal there, the same as from a receiver. **The battery stays off** until
its step in the example.

1. **Free the red wire:** on the servo plug of the ESC, lift the small tab over the
   red wire with a needle and pull the wire out. Wrap its contact in insulating
   tape. Why: many ESCs put out a voltage of their own on the red wire, for the
   receiver. It must not reach the RCbench.
2. **Plug in the ESC:** put the plug on the second place from the left. The signal
   wire (orange, yellow or white) goes on top, minus (brown or black) at the bottom.

Why the second place? The first, J2-1, already belongs to [your
servo](FirstServo.md). Both stay assigned this way. ARM on the page MOTOR & ESC
switches only the motor on, the servo does not move.

## Set up

You do this the first time only. The RCbench saves it by itself.

1. **Switch the RCbench on:** plug the USB-C charger into the wall socket, then its
   USB-C cable into the RCbench. The start page appears.
2. ![The way in 4 steps: SETUP on the start page, OUTPUTS, protocol MOTOR PWM, J2-2](img/first-motor-outputs.png)

   **Assign the place:** this tells the RCbench that an ESC is on J2-2. Tap SETUP,
   then OUTPUTS. Tap the field under PROTOCOL and choose MOTOR PWM. Then tap J2-2.

   **Never take SERVO PWM for an ESC:** a servo moves to its center when it is
   switched on, for the ESC that would be half throttle.

   Does the panel ask whether to move the pin? Then the place was assigned to a
   servo. If none is plugged in there any more, tap MOVE PIN.
3. Tap OUTPUTS at the top left, then SETUP. You are back on the start page.

## Example: does my motor turn the right way?

For example after soldering on new plugs.

![The way: tap MOTOR & ESC on the start page, then TARGET reads J2-2](img/first-motor-way.png)

1. **Open the page:** tap MOTOR & ESC. TARGET on the right reads J2-2.
2. **Plug in the battery:** keep hands and cables away from the motor, then connect
   the battery to the ESC. The ESC may beep: it has no signal yet.
3. ![LIVE before it is switched on: 1 points at SAFE, 2 at J2-2 in TARGET, 3 at the green button ARM](img/first-motor-arm.png)

   **Switch on:** the top of the screen reads SAFE (at rest, no signal), the
   throttle is at 0. Hold ARM (switch on) at the bottom for 2 seconds. The top then
   reads ARMED (switched on) in red. The ESC gets throttle 0 and usually confirms it
   with tones. Wait for them to end.
4. ![LIVE, switched on: 1 points at ARMED, 2 at the THROTTLE bar, 3 at DISARM, 4 at STOP](img/first-motor-live.png)

   **Open the throttle:** drag the THROTTLE bar slowly to the right until the motor
   runs. `-1` and `+1` change the throttle by 1%.
5. **Look and listen:** does it turn the way your propeller needs? Does it run
   evenly, without jerks?
6. **Switch off:** tap DISARM (switch off). The signal is gone at once, the motor
   runs down.
7. **Unplug the battery,** before anything else. DISARM switches only the signal
   off: the ESC has voltage as long as the battery is connected.
8. **The wrong way?** Swap two of the three motor wires and begin again at step 1.
9. **Unplug the ESC** when you are done.

**STOP** switches everything off at once, not only the motor. After that hold STOP
for 2 seconds to go on.

**What else switches it off:** when you leave the page or the link between panel and
carrier breaks, the signal goes off by itself. The throttle always starts at 0 on
the next ARM.

**In the browser** some things differ: J2-2 is already assigned to a servo there,
TARGET reads J2-1, and ARM does not switch on.

## Extensions

- **Speed:** if your ESC can do DShot (a digital signal), choose DSHOT300 BIDIR on
  OUTPUTS instead of MOTOR PWM. It then reports the speed over the same cable. Set
  Motor poles on MOTOR & ESC under OPTIONS for it: count the magnets of the bell.
  Example: 14 magnets, so 14.
- **Voltage, current and power:** these need the
  [power node](Nodes.md#the-power-node). It is a small meter, goes between battery
  and ESC and sends its values over Bluetooth. Without it there are dashes. Example:
  you see which of two motors draws more current at the same throttle.
- **Recording:** with an SD card in the panel, every run is saved by itself. You find
  it under [LOGS](Screens-bench.md#logs).
- **Set up the ESC:** under PROGRAM you change the settings in the ESC.
  [Which ESC, which row?](Screens-bench.md#set-up-the-esc)
- **Balance a propeller:** this needs the balance node.
  [Balance a propeller](FirstBalance.md)

### Details

- MOTOR PWM is a pulse of 1000us at throttle 0 to 2000us at full throttle, 50 times
  a second. Both ends are set under OPTIONS.
- MOTOR & ESC switches no supply. While the PD mini is off, the RCbench puts no
  voltage on the middle row of J2.
- In SAFE the signal wire stays at 0V, without pulses. On DISARM and STOP the pulses
  end without a ramp. How fast an ESC then switches the motor off is up to the ESC;
  it is not measured.
- When the IOmcu, the control chip on the carrier, hears nothing from the panel for
  200ms, it switches all outputs off itself.
- On the older carrier V1 the plug goes in [the other way
  round](Carrier.md#connectors-j1-and-j2): signal at the bottom.
- A hand-wired RCbench has no J2. Choose the pin on OUTPUTS there.
- Everything about the page: [Motor & ESC](Screens-bench.md#motor--esc). How the
  RCbench stops: [Safety](Safety.md).

**Something does not work?**

- The ESC goes on beeping after ARM and the motor stands still:
  [Problem 69](Problems.md#the-esc-beeps-after-arm-and-the-motor-does-not-start).
- The motor runs, but the speed is missing:
  [The ESC runs and shows no telemetry](Problems.md#the-esc-runs-and-shows-no-telemetry).
- TARGET reads NO MOTOR PIN: [assign the place again](#set-up).
