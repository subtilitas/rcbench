# The servo node in the bench's screens

<sub>**English** · [Deutsch](RemoteServo-de.md)</sub>

![SERVO NODE on the panel: the 9 places S1 to S9 with voltage and current](img/snode.png)

The servo node(9x) gives you 9 more places for servos, S1 to S9, with no cable to
the RCbench. It pays off when many servos are plugged in at once, for example those
of a whole model. It is an extra: for single servos J1 and J2 are enough.

## What you need

- **The servo node(9x)** with a supply voltage of its own. The panel and its
  supplies must not feed it while you connect it.
- **Servos that fit.** All 9 places get the same voltage, 0.8 to 8.4V. Above 4.0A at
  one place the node switches everything off.

On the node and on the panel the common plus of all 9 places is called RAIL.

## Connect it once

![SETUP > WIRELESS, SERVO NODE chosen on the left, on the right the rows to scan and pair; here the node runs already](img/setup-wireless-srv.png)

First the panel finds the node:

1. On the panel open SETUP > WIRELESS in the menu. Tap SERVO NODE on the left.
2. Set Servo node to ON with `>`. Wait until the left list stops showing BLUETOOTH
   STARTING.
3. Tap Scan for node, wait 10s, tap your node and then BIND.
4. Tap SEARCH at the top left, then SAVE.

Then you pair the two. Only after that may the panel switch servos on at the node:

![The node's boot screen with the MENU button](img/node-srv-splash.png)

1. Switch the node off and on. On the node tap MENU within 10s.
2. Tap BOND and hold PAIR for 2s.
3. Within 30s hold Pair node on the panel for 2s.
4. Both show the same number. Hold SAME NUMBER on the node for 2s and Same number on
   the panel for 2s. The panel shows BONDED (paired).

## Move the first servo

![SERVO NODE, the TEST tab](img/snode-test.png)

The test moves the servo at 4.8V and then at 6.0V. Take a servo that stands 6.0V.

1. Plug the servo into S1. Its horn must be free to turn.
2. Open SERVO in the menu, then SERVO NODE. Under CHANNELS tap the source of S1 and
   choose BENCH. The panel then drives this place, not a receiver.
3. Open SETUP > OUTPUTS in the menu. Tap SERVO NODE on the left, choose SERVO PWM as
   the protocol and tap S1. Wait for WRITTEN.
4. Go back to SERVO > SERVO NODE and tap TEST.
5. Tap CHANNELS and choose S1 alone.
6. Hold `HOLD 2s: ARM + START`. The servo moves. The right side then shows how much
   current it draws and whether it passed.

STOP on the panel switches the node off too. If the node asks on its own screen,
hold there for 2s.

## What else you can do with it

- **Set up a whole model:** SERVO > PLANE takes you through it servo by servo:
  [Planes](Planes.md).
- **Move a servo by hand:** S1 to S9 are in the same PORT list on SERVO as J1 and
  J2. What you have to switch on first: [What a task takes](#what-a-task-takes).
- **Program servos:** KST, Chaservo and Hitec work on S1 to S9 too.

## Extras

- **The screen on the node** shows current and voltage of every place:
  [The servo node's screen](Nodes-servo.md).
- **With a receiver:** The node can pass your receiver's signals on to the servos
  while it is ARMED (switched on). The panel calls this source PASS-THROUGH.

## Details

The servo node is an
ES3C28P display board beside a second IOmcu: board 4, the servo node(9x)'s
RP2354B, or board 3, the Core2350B. The panel reaches the node over
Bluetooth LE (low energy); the node polls its IOmcu over a UART (universal
asynchronous receiver-transmitter) at 1,000,000 baud. The panel then
drives two IOmcus: its own over CAN (controller area network) and the
node's. This page lists where the node's ports appear in the panel's
screens and what each screen does with them. The pages it links hold the
rules:

| Page | What it holds |
| --- | --- |
| [The servo node's screen](Nodes-servo.md) | the node's own screen, its ARM and ACCEPT cards, its rail, the link to the panel, the page tunnel |
| [Screens](Screens.md) | WIRELESS, OUTPUTS, SERVO's PORT list and the status band |
| [Servo](Servo.md) | SERVO NODE and its tabs, LIVE, SWEEP and RUDDER on a node port, the programmers on a node port |
| [Safety](Safety.md#two-iomcus-the-bench-and-the-servo-node) | the one bench state of both IOmcus, what ends a run, the timeouts |

## The link

SETUP > WIRELESS > SERVO NODE binds the node and switches the link on
([WIRELESS: the servo node](Screens-setup.md#wireless-the-servo-node)). The
panel sends a KEEPALIVE every 50ms; the node latches PANEL LOST 300ms
after the last one and switches every output off. Panel and node bond
once (PAIR on the node's BOND screen, then `Pair node` on the panel,
[Bonding](Nodes-servo.md#bonding)); until the link is bonded the panel
refuses ARM NODE and every run on the node's outputs.

The bench screens take a node on board 4 only. A node on board 3 keeps
the SERVO NODE screen, SETUP > WIRELESS and ARM NODE; its ports are grey
in SERVO's PORT list and its outputs grey on OUTPUTS.

## Port names

| Where | Name |
| --- | --- |
| PORT button, footer, PORT list, alert band | `NODE S3`, 8 characters at most |
| full name (OUTPUTS cells, logs) | `SERVO NODE S3 GPIO 18`, 21 characters at most; the GPIO (general-purpose input/output) from the node board's catalogue |

`NODE` never starts a local pin's name
([Screens, Servo](Screens-bench.md#servo)).

## Holds on the node's screen

The node's cards ask for a 2s hold on its screen before an ARM or the
tunnel of a panel takes effect
([The ARM card](Nodes-servo.md#the-arm-card)). One exception: with APP
MODE on at the node, an ARM from a bonded panel or app arms at once,
without the ARM card.

| Card | Opened by | Its 2s hold |
| --- | --- | --- |
| ARM card | every ARM of the node outside a LIMIT RUN or RUDDER AUTO, but one from a bonded link with APP MODE on: ARM NODE, LIVE, SWEEP or RUDDER on a node port, a SERVO NODE TEST run | arms the node's IOmcu for the roles asked, within 10s of the card's opening |
| RUN card, `ARM FOR ONE RUN` | the first ARM of a LIMIT RUN or RUDDER AUTO on a node port (SRV_RUN) without [the panel's grant](Nodes-servo.md#the-panels-grant) | arms as the ARM card does and grants the run: the run's later ARMs, after each programmer session, take no card ([The run grant](Nodes-servo.md#the-run-grant)) |
| ACCEPT card | the panel, once a screen needs the page tunnel ([The panel's ACCEPT](Nodes-servo.md#the-panels-accept)) | accepts the link and arms nothing |

The page tunnel reads and writes the node IOmcu's pages. It answers
reads on an accepted link, until the link ends. Its writes and every ON
need the node's latch clear as well.

A servo node(9x) accepts a paired panel by itself while APP MODE is on, on a new link and
after a STOP, once the panel's STOP is reset. With APP MODE off, and on an older
node, a 2s hold on the node's ACCEPT card accepts the link and ends the latch.
Accepting switches nothing on.

OUTPUTS, every SERVO function screen on a node port (LIVE, SWEEP,
RUDDER, TEST, LIMIT RUN, RUDDER AUTO, KST, HITEC), SERVO NODE's TEST
and BUS tabs, and MOTOR & ESC's ESC wire and YGE pages ask for ACCEPT
themselves, one ask while the screen needs the node. SERVO NODE's
other tabs ask none.

## Screens with node ports

| Screen | On a node port | Rules |
| --- | --- | --- |
| SERVO hub, last tile | opens SERVO NODE; grey with `NO SERVO NODE BOUND` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE | 7 tabs: CHANNELS, PASS, POWER, GRAPH, LOG, TEST, BUS. The rail, the ports, each channel's source, the channel stream, the `RSRVnnn.CSV` log | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE > TEST | the automatic test of up to 9 servos in one run on the node's rail; `NTESTnnn.CSV` and `.TXT` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE > BUS | what each of the 9 wires carries; opens the programmers on a port; `HOLD 2s: READ ALL 9` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO's PORT list | `NODE S1` to `NODE S9` while Servo node is ON | [Screens, Servo](Screens-bench.md#servo), [Servo](Servo.md#servo-node-ports-as-the-target) |
| SERVO LIVE, SWEEP, RUDDER | drive a node port; a sweep 1.00Hz at most | [Servo](Servo.md#live-sweep-and-rudder-on-a-node-port) |
| SERVO LIMIT RUN, RUDDER AUTO | run on a node port: the port's windows of the channel stream are the meter, the node's stall rule 1.00A for 400ms, one 2s hold on the panel for the whole run, and one on the RUN card where the ARM row says so; travel time not judged | [Servo](Servo.md#test-limit-run-and-rudder-auto-on-a-node-port) |
| SERVO TEST | its `HOLD 2s: ARM + START` on a node target starts SERVO NODE > TEST on that port | [Servo](Servo.md#test-limit-run-and-rudder-auto-on-a-node-port) |
| SERVO > PLANE | a plane set up on S1 to S9, and its batch: one test after the other on the node's ports | [Planes, A plane on a servo node](Planes.md#a-plane-on-a-servo-node) |
| SERVO > KST, SERVO > HITEC | sessions on a node port; classic Hitec from a node IOmcu of link protocol 4.47 on | [Servo](Servo.md#programmers-on-a-node-port), [Nodes-servo](Nodes-servo.md#programmers-on-the-nodes-ports) |
| MOTOR & ESC > PROGRAM, ESC wire and YGE | program an ESC (electronic speed controller) on a node port | [Nodes-servo](Nodes-servo.md#esc-programming-on-the-nodes-ports) |
| OUTPUTS | board switch `BENCH IOMCU`, `SERVO NODE`; binds S1 to S9 to a protocol or a programming port | [Screens, Outputs](Screens-setup.md#two-boards-the-servo-node) |
| Status band | `ARMED NODE`, `ARMED MOTOR + NODE`, `CONFIRM ON NODE`, `NODE RAIL ON`, `NODE PORT ON`, `NODE LOST` | [Screens, The status band](Screens.md#the-status-band) |
| SETUP > WIRELESS > SERVO NODE | link, ARM NODE (every role, the node's pass-through), SAFE NODE | [Screens](Screens-setup.md#wireless-the-servo-node) |

## What a task takes

| Task | On the panel | On the node |
| --- | --- | --- |
| Bind a node port | OUTPUTS, segment `SERVO NODE`, a tap on S1 to S9, the node SAFE | the ACCEPT card's hold with APP MODE off or on an older node |
| LIVE, SWEEP or RUDDER | target `NODE S3`; the port's SOURCE BENCH (a tap on the PORT row); the node's rail and the port on (SERVO NODE > POWER, 2s holds); ARM's 2s hold | the ACCEPT card's hold with APP MODE off or on an older node, unless the link holds one; the ARM card's hold within 10s |
| LIMIT RUN or RUDDER AUTO | target `NODE S3`; the port's SOURCE BENCH (SERVO NODE > CHANNELS); `PROG PORT` ticked for the port in place of SERVO PWM (OUTPUTS, segment `SERVO NODE`); the node's rail at 4.90 to 5.10V (SERVO NODE > POWER); `HOLD 2s: ARM + START` | the ACCEPT card's hold with APP MODE off or on an older node, unless the link holds one; one RUN card hold for the whole run where the ARM row reads `2s HERE, 2s ON NODE` |
| TEST of up to 9 servos | SERVO NODE > TEST, `HOLD 2s: ARM + START` | the ACCEPT card's hold with APP MODE off or on an older node, unless the link holds one; the ARM card's hold within 10s |
| Read or write a KST or Hitec servo | `PROG PORT` ticked for the port (OUTPUTS, segment `SERVO NODE`); target `NODE S3`, CONNECT | the ACCEPT card's hold with APP MODE off or on an older node |
| Program an ESC | PROGRAM's ESC wire or YGE page, PORT `NODE S3`, CONNECT's 2s hold | the ACCEPT card's hold with APP MODE off or on an older node |
| Read all 9 servos | SERVO NODE > BUS, `HOLD 2s: READ ALL 9` | the ACCEPT card's hold with APP MODE off or on an older node, unless the link holds one |
| The node's pass-through, the rail and ports by hand | SERVO NODE's `HOLD 2s: ARM NODE`, or Arm node on SETUP > WIRELESS > SERVO NODE; then POWER's ONs, 2s holds | the ARM card's hold within 10s |

SERVO NODE's ONs (RAIL ON, a port's ON, a raise of the set point) are
taken only on a link that took a hold on the node's card. ARM on a SERVO
screen switches neither the node's rail nor a port on, and LIMIT RUN and
RUDDER AUTO switch neither either. A TEST run switches the rail and its
ports on after the node reads ARMED.

## Safety in short

- The node arms first, then the local bench. A run that needs the node
  while the local bench is ARMED is refused:
  `DISARM FIRST: THE SERVO NODE ARMS BEFORE THE BENCH`.
- STOP and every error switch both IOmcus to SAFE with every output off,
  and so do DISARM and the end of a run that holds the node.
- The node lost with an output live, its frames 500ms old, its channel
  stream 300ms old while ARMED, and a page tunnel session without an
  answer for 1000ms are errors of the panel.
- An OFF the node does not take for 1000ms is an error too: pull the node's
  supply. No ARM is taken until the node takes the OFF or its link ends.

[Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)
has the rules and the table of both IOmcus side by side.

## Current limitations

- LIMIT RUN and RUDDER AUTO need a programming port on the output, LIVE,
  SWEEP, RUDDER and TEST a SERVO PWM slot: the IOmcu gives a pin to one of
  them, so OUTPUTS is changed between the two. It has 4 programming ports, so
  4 outputs at most are set up for runs at once. A run's pulses go at 50Hz.
- Motor runs on node outputs (MOTOR & ESC's runs, THROTTLE, ESC STICK) are
  not available yet.
- On a node port no run judges travel time: the node's 50ms sense windows
  do not time a move.
- The RUN card's grant ends after 30000ms of SAFE; a programmer session longer
  than that needs a second hold on the RUN card.
- Classic Hitec servos (HS-5xxx, HS-7xxx) program on a node port only when
  the node's IOmcu speaks link protocol 4.47 or later; an older one refuses
  them.
- No screen arms both IOmcus in one run: a local run joins a node that ARM
  NODE armed before.
- Not measured on hardware: the radio's throughput at 20 channel packets
  a second, the time of a page tunnel job, the command's delay to a node
  servo (about 150ms after a local one at a 50ms connection interval,
  computed).
