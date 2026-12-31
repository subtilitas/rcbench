# Your first motor

<sub>**English** · [Deutsch](FirstMotor-de.md)</sub>

Does my motor run? Here you connect motor, ESC and battery and open the throttle
for the first time. You need no add-on for it.

## What you need

![The wiring: signal and minus go from the ESC to the servo port (J2), place 2 from the left. The red wire stays free and insulated. The motor is mounted solid, without a propeller. The battery goes to the ESC last](img/first-motor-wiring.png)

- the finished RCbench with its USB-C charger
- a motor, screwed firmly to a board or a motor mount, **without a propeller**
- the ESC (electronic speed controller) that suits it. The motor is already
  connected.
- the battery for the ESC. It supplies the current for the motor. It stays
  unplugged until its step below.

The ESC goes to the **servo port (J2)**, the left one seen from the front. It gets
only its signal there, the same as from a receiver.

## Prepare once

Battery and ESC are not plugged in yet.

1. **Free the red wire:** on the servo plug of the ESC, lift the small tab over the
   red wire with a needle and pull the wire out. Wrap its contact in insulating
   tape. Why: many ESCs put out a voltage of their own on the red wire, for the
   receiver. It must not reach the RCbench.
2. **Switch the RCbench on:** plug the USB-C charger into the wall socket, then its
   USB-C cable into the RCbench. The start page appears.
3. ![The way in 4 steps: SETUP on the start page, OUTPUTS, protocol MOTOR PWM, J2-2](img/first-motor-outputs.png)

   **Assign the place:** this tells the RCbench that an ESC is on J2-2. Tap SETUP,
   then OUTPUTS. Tap the field under PROTOCOL and choose MOTOR PWM. Then tap J2-2.
   The RCbench remembers it.
4. Tap OUTPUTS at the top left, then SETUP. You are back on the start page.

Why J2-2 and not J2-1? J2-1 already belongs to [your first servo](FirstServo.md).
Both stay assigned this way.

## Run the motor

![The way: tap MOTOR & ESC on the start page, then TARGET reads J2-2](img/first-motor-way.png)

1. **Open the page:** tap MOTOR & ESC. TARGET on the right reads J2-2.
2. **Plug in the ESC:** put the plug on the second place from the left. The signal
   wire (orange, yellow or white) goes on top, minus (brown or black) at the bottom.
3. **Plug in the battery:** keep hands and cables away from the motor, then connect
   the battery to the ESC. The ESC may beep now: it has no signal yet.
4. ![LIVE before it is switched on: 1 points at SAFE, 2 at J2-2 in TARGET, 3 at the green button ARM](img/first-motor-arm.png)

   **Switch on:** the top of the screen reads SAFE (at rest, no signal). Hold ARM
   (switch on) at the bottom for 2 seconds. The top then reads ARMED (switched on) in
   red. The ESC gets throttle 0 and usually confirms it with tones. Wait for them to
   end.
5. ![LIVE, switched on: 1 points at ARMED, 2 at the THROTTLE bar, 3 at DISARM, 4 at STOP](img/first-motor-live.png)

   **Open the throttle:** drag the THROTTLE bar slowly to the right until the motor
   runs. `-1` and `+1` change the throttle by 1%.
6. **Switch off:** tap DISARM (switch off). The signal is gone at once, the motor
   runs down.
7. **Unplug the battery,** before anything else. The ESC has voltage as long as it
   is connected.
8. **Unplug the ESC.**

**STOP** switches everything off at once, not only the motor. After that hold STOP
for 2 seconds to go on.

**What else switches it off:** when you leave the page or the link between panel and
carrier breaks, the signal goes off by itself. The throttle always starts at 0 on
the next ARM.

**It does not work?**

- The motor turns the wrong way: battery off, then swap two of the three motor
  wires.
- The ESC goes on beeping after ARM and the motor stands still:
  [Problem 69](Problems.md#the-esc-beeps-after-arm-and-the-motor-does-not-start).
- TARGET reads NO MOTOR PIN: assign the place again.

## Extras

- **Speed:** if your ESC can do DShot, choose DSHOT300 BIDIR on OUTPUTS instead of
  MOTOR PWM. It then reports the speed over the same cable. Set Motor poles under
  OPTIONS for it: count the magnets of the bell.
- **Voltage, current and power:** these need the [power node](Nodes.md). It is a
  small meter, goes between battery and ESC and sends its values over Bluetooth.
  Without it there are dashes.
- **Recording:** with an SD card in the panel, every run is saved by itself. You find
  it under [LOGS](Screens-bench.md#logs).
- **Set up the ESC:** [Which ESC, which row?](Screens-bench.md#set-up-the-esc)

## Details

- MOTOR PWM is a pulse of 1000us at throttle 0 to 2000us at full throttle, 50 times
  a second. Both ends are set under OPTIONS.
- MOTOR & ESC switches no supply. While the PD mini is off, the RCbench puts no
  voltage on the middle row of J2.
- In SAFE the signal wire stays at 0V, without pulses. On DISARM and STOP the pulses
  end without a ramp. How fast an ESC then switches the motor off is up to the ESC;
  it is not measured.
- When the IOmcu hears nothing from the panel for 200ms, it switches all outputs off
  itself.
- On the older carrier V1 the plug goes in [the other way
  round](Carrier.md#connectors-j1-and-j2): signal at the bottom.
- A hand-wired RCbench has no J2. Choose the pin on OUTPUTS there.
- Everything about the page: [Motor & ESC](Screens-bench.md#motor--esc). How the
  RCbench stops: [Safety](Safety.md).
