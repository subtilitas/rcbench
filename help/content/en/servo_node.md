---
screen: SERVO_NODE
title: Servo node
order: 25
---

# Servo node

SERVO NODE shows and drives the 9 servo ports of the servo node, S1 to S9, from the panel. Each port has a servo signal, a measured current and voltage and, where the board has one, a power switch of its own. The panel reaches the node over Bluetooth LE (Low Energy). SERVO NODE opens from the last tile of [SERVO](servo.md); the home tag goes back there.

![SERVO NODE: CHANNELS, the node ARMED](view:snode)

## What you can do here

| Task | Tab |
|---|---|
| see what each servo gets and draws | [CHANNELS](#channels), [GRAPH](#graph) |
| put a receiver through to the servos and compare both pulses | [PASS](#pass) |
| set the servo voltage, switch the rail and single ports | [POWER](#power) |
| record pulse, current and voltage of all ports | [LOG](#log) |
| test up to 9 servos in one run | [TEST](#test) |
| open a servo or ESC programmer on a port, or read all 9 servos | [BUS](#bus) |

Moving one servo by hand, a sweep and a limit run on a node port are on [SERVO](servo.md): choose `NODE S1` to `NODE S9` there as the PORT. What each port carries is set on [Outputs](outputs.md), segment SERVO NODE.

## Bring a servo to life

1. Bind the node once: SETUP > WIRELESS > SERVO NODE, Servo node ON, Scan for node, then the node in the list. Pair the two there as well ([Wireless](setup-wireless.md#the-servo-node)). Until then the tile on SERVO reads `NO SERVO NODE BOUND`.
2. Open SERVO NODE and its tab POWER. Set the set point with `-0.1` and `+0.1` to a voltage every servo on the node takes: one rail feeds all ports.
3. Tap the channel's source on CHANNELS: PASS-THROUGH for the receiver, BENCH for the panel. This needs the node SAFE.
4. Hold `HOLD 2s: ARM NODE` for 2s. If the node shows its card, hold 2s on the node's screen within 10s. With APP MODE on at the node a paired panel arms it without the card. From here on a servo with power follows its source.
5. Hold `HOLD 2s: RAIL ON` for 2s, then `HOLD 2s: ON` on the port's tile, or `HOLD 2s: ACTIVE PORTS ON` for every port in use.
6. To end: `DISARM`, `RAIL OFF` and `PORT OFF` act as soon as you touch them. STOP on the panel switches the node to SAFE with every output off.

Leaving SERVO NODE switches the node to SAFE. The rail and the ports stay as they are; the tile on SERVO names them.

## The strip and the footer

| Part | What it shows or does |
|---|---|
| `HOLD 2s: RAIL ON`, `RAIL OFF` | the servo voltage of all ports. ON takes a 2s hold and an ARM NODE before it on this link; OFF acts on the press and takes every port with it |
| rail state | `RAIL OFF`, `RAIL STARTING`, `RAIL ON 6.02V` in red, `RAIL FAULT` with its reason |
| SET, TOTAL, PORTS, VIN | the set point, the current of all channels together, the ports switched on, the voltage that feeds the node |
| `20/s GAPS 3` | the packets a second from the node and the packets lost on this link |
| footer | the tab, and what is live: `S1-S6 LIVE: 5 PASS, 1 BENCH` in red, `RAIL ON 6.02V, PORTS S1-S6` in red, or `NODE: NO OUTPUT LIVE` |
| `HOLD 2s: ARM NODE`, `HOLD 2s ON THE NODE`, `DISARM` | arms the node; waits for the hold on the node; back to SAFE on the press |

A value older than 300ms reads `--`.

## CHANNELS

One row a port: its source, its power, the pulse in from the receiver and the pulse out to the servo, both on one bar, then CURRENT, PEAK and VOLT. `RX LOST` stands in place of a pulse that does not come in from the receiver.

| Tap on | Does |
|---|---|
| a source | opens the list OFF, PASS-THROUGH, BENCH and ALL 9: PASS-THROUGH; SAFE only |
| the rest of a row | opens the channel's view |

![S6's source list](view:snode-source)

| PORT reads | Meaning |
|---|---|
| ON | the port has power |
| PWR OFF | the port's switch is off |
| NO SWITCH | the board has no switch for it: the port follows the rail |
| BEC | another source, a BEC (battery eliminator circuit), feeds the port. It gets no power from the node; unplug the BEC's plus wire first |
| CRIT 4.0A | the port reached its critical limit and stopped the rail |

The channel's view has the same figures large, the input's rate, missed and received pulses, and the last 10s of current and pulse. `< S1` and `S3 >` step to the next channel, RESET PEAKS starts every channel's peak again, the port's own switch is in the footer.

![The view of S2](view:snode-channel)

## PASS

PASS sets the receiver's pulse beside the servo's. DIFF is out less in, in us, amber when it is not 0. FRAME RATE is the input's, MISSED counts pulses that did not come in time and FRAMES those that did. Under the rows stand the glitches of all inputs and the state of the capture.

![PASS](view:snode-pass)

ALL PASS-THROUGH gives all 9 channels to the receiver, ALL BENCH all 9 to the panel, both SAFE only. RESET COUNTS sets MISSED, FRAMES and GLITCHES to 0.

## POWER

![POWER, the rail on](view:snode-power)

The left card holds the rail, the right side a tile a port.

- `-0.1` and `+0.1` move the set point between 0.80V and 8.40V and repeat while held. With the rail on, a higher voltage waits: the field reads `HOLD 2s: SET 6.30V` and takes a 2s hold. A lower one goes out at once.
- PORT CHECK names the ports the board found, CRITICAL LIMIT the current at which a port stops the rail (4.00A as delivered), BEC FOUND the ports fed by another source.
- `HOLD 2s: ON` on a tile switches that port on, `PORT OFF`, a red outline, off on the press.
- ALL PORTS OFF acts on the press and leaves the rail as it is. While the node is linked and sends no state, RAIL OFF, PORT OFF, ALL PORTS OFF and DISARM are all there and go out, whatever was on before. ACTIVE PORTS ON switches on every port in use that has a switch and no BEC.

![A higher voltage waits for its hold](view:snode-raise)

## GRAPH

![GRAPH](view:snode-graph)

9 tiles, one trace a channel: CURRENT, PULSE (in white, out cyan) or VOLTAGE over 10s or 60s. `SCALE: OWN` gives each tile its own range, `SCALE: SHARED` one range for all. Packets the radio lost leave a break. A tap on a tile opens the channel's view.

## LOG

![LOG](view:snode-log)

LOG writes `RSRVnnn.CSV`, one row a packet, 20 or 10 a second, with pulse, current and voltage of all 9 channels.

- With Auto logs ON on [SD CARD](setup.md#sd-card) each ARMED time is recorded by itself.
- START LOG records SAFE or ARMED until STOP LOG. It needs User logs ON.
- GAPS counts the packets that did not arrive. GRAPH opens the last log on [Logs](logs.md).

The right card lists the last 8 packets of one channel.

## TEST

TEST runs the automatic test on up to 9 servos. The rail is their supply and each port measures its own servo. The servos move: clear their horns first.

![TEST, ready](view:snode-test)

| Choice | What it sets |
|---|---|
| CHANNELS | the servos of the run; DEFAULT takes each port with a switch, a SERVO PWM slot and no BEC |
| MOVE | ONE BY ONE, ALL TOGETHER, or both |
| SAG LIMIT | how far a port's voltage may drop under the step before the run fails; OFF does not judge it |
| HV SERVO | a 2s hold frees the 7.40V and 8.40V steps, for servos rated for them |

The voltage steps and the current limits are those of TEST on [SERVO](servo.md).

1. Bind a SERVO PWM slot to each port on [Outputs](outputs.md).
2. Hold `HOLD 2s: ARM + START`, and on the node if its card opens. Ports outside the run go off, because the rail is shared.
3. Wait, or end the run with STOP TEST, which acts on the press.
4. Read the table: idle, holding and highest current, the lowest port voltage and the moves seen. A tap on a row lists that servo's steps. GRAPH and REPORT open the run's files.

![A run complete](view:snode-test-done)

| Verdict | Meaning |
|---|---|
| PASS | every figure is inside the limits |
| FAIL | the idle or the holding current was over its limit, or the current reached the stall threshold |
| NOT MEASURABLE | a move did not show in the current: check the plug and whether the servo turns |

The run also fails when a port's voltage sags to SAG LIMIT.

## BUS

![BUS, S3 chosen](view:snode-bus)

BUS shows what each port carries. A tap on a row chooses the port; KST, HITEC, ESC WIRE and YGE then open that programmer on it. A servo programmer needs PROG PORT on the port ([Outputs](outputs.md)).

`HOLD 2s: READ ALL 9` reads the KST or Hitec D servo on each port in turn, one port on at a time, and writes nothing. With a port on it reads `READ ALL 9`, and a tap asks first, because the ports go off. LEAVE ends it on the press. Classic Hitec servos are read one by one with HITEC.

![The question before READ ALL 9](view:snode-bus-ask)

## Messages

| The panel says | What to do |
|---|---|
| `NO SERVO NODE BOUND: SCAN AND BIND ONE UNDER WIRELESS IN SETUP` | bind the node on [Wireless](setup-wireless.md#the-servo-node) |
| `NO LINK TO THE NODE` | an OFF cannot go out: bring the node closer or switch it on |
| `NOTHING FROM THE NODE YET: SWITCH IT ON` | power the node and wait for its link |
| `ARM THE NODE FIRST: HOLD 2s ON ARM NODE, AND ON THE NODE IF IT ASKS` | the node takes an ON only after an ARM on this link |
| `SOURCE CHANGES ON SAFE ONLY: TAP SAFE NODE FIRST` | press DISARM, then change the source |
| `STOPPED: PRESS STOP, THEN HOLD IT 2s` | the panel's STOP is latched: reset it |
| `ARM NOT CONFIRMED ON THE SERVO NODE: IT STAYS SAFE. HOLD ARM, THEN 2s ON THE NODE` | the 10s for the hold on the node passed |
| `NO SERVO NODE ARM WITHOUT A BOND: PAIR THE SERVO NODE FIRST` | pair panel and node on Wireless |
| `5.12V ON S8: ANOTHER SOURCE (BEC) FEEDS THIS PORT. UNPLUG ITS PLUS WIRE FIRST` | take the plus wire of the BEC or the ESC out of the port's plug |
| `SERVO NODE RAIL TRIPPED: CRIT S4. ALL OFF, SAFE. CHECK SERVOS AND WIRES` | S4 reached its critical limit. Unplug it, look for a blocked horn or a short, then switch on again |
| `SERVO NODE LOST, OUTPUT ON: ALL OFF. MOVE IT CLOSER. PRESS STOP, THEN HOLD IT 2s, THEN ARM` | the radio link ended with an output live. Do as the text says |
| `S3: NO SERVO PWM SLOT, OR A THROTTLE: BIND ONE IN OUTPUTS` | TEST needs SERVO PWM on S3 |
| `SERVO NODE REFUSED ...: ...` | the node did not take the request; the second half says why and what to do |

![A trip on S4](view:snode-fault)

## Current limitations

- The rows of CHANNELS (33px), PASS (27px) and BUS (27px) are under the 48px of the other controls.
- The critical limit is shown here and is not set here.
- A sag shorter than a 50ms window shows reduced.
- TEST does not judge travel time: 50ms windows do not time a move. Its choices are not kept over a restart.
- The 20 rows a second of the log are not measured on hardware.
- A node on board 3 has this screen and ARM NODE. Its ports are not offered on SERVO and OUTPUTS.

## Related pages

- [Servo](servo.md): LIVE, SWEEP, RUDDER and the runs on a node port.
- [Wireless](setup-wireless.md#the-servo-node): bind and pair the node.
- [Outputs](outputs.md): what each port carries.
- [The servo node's own screen](https://github.com/subtilitas/rcbench/blob/main/docs/Nodes-servo.md): its cards, its rail and its menu.
- [Every figure of SERVO NODE](https://github.com/subtilitas/rcbench/blob/main/docs/Servo.md#servo-node-the-servo-nodes-channels).
