# The servo node in the bench's screens

<sub>**English** · [Deutsch](RemoteServo-de.md)</sub>

The remote servo node adds 9 servo ports, S1 to S9, to the bench. It is an
ES3C28P display board beside a second IOmcu: board 4, the rsn9 carrier's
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
([WIRELESS: the servo node](Screens.md#wireless-the-servo-node)). The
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
([Screens, Servo](Screens.md#servo)).

## Holds on the node's screen

No ARM and no tunnel from a panel takes effect on the node by itself. Two
cards on its screen ask for a 2s hold
([The ARM card](Nodes-servo.md#the-arm-card)):

| Card | Opened by | Its 2s hold |
| --- | --- | --- |
| ARM card | every ARM of the node: ARM NODE, a SERVO run on a node port, a SERVO NODE TEST run | arms the node's IOmcu for the roles asked, within 10s of the card's opening |
| ACCEPT card | the panel, once a screen needs the page tunnel ([The panel's ACCEPT](Nodes-servo.md#the-panels-accept)) | accepts the link and arms nothing |

The page tunnel reads and writes the node IOmcu's pages. It answers
reads on a link that took a hold on either card, until the link ends.
Its writes and every ON need the node's latch clear as well: after a
STOP or PANEL LOST only a hold on a card ends the latch.

OUTPUTS, SERVO > KST and SERVO > HITEC on a node port, and MOTOR & ESC's
ESC wire and YGE pages ask the ACCEPT card themselves. SERVO NODE and
SERVO LIVE, SWEEP and RUDDER ask none: they read the node's bindings
through the tunnel, so they find them read only on a link that took a
hold before, as binding a port on OUTPUTS does.

## Screens with node ports

| Screen | On a node port | Rules |
| --- | --- | --- |
| SERVO hub, ninth tile | opens SERVO NODE; grey with `NO SERVO NODE BOUND` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE | 7 tabs: CHANNELS, PASS, POWER, GRAPH, LOG, TEST, BUS. The rail, the ports, each channel's source, the channel stream, the `RSRVnnn.CSV` log | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE > TEST | the automatic test of up to 9 servos in one run on the node's rail; `NTESTnnn.CSV` and `.TXT` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO NODE > BUS | what each of the 9 wires carries; opens the programmers on a port; `HOLD 2s: READ ALL 9` | [Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels) |
| SERVO's PORT list | `NODE S1` to `NODE S9` while Servo node is ON | [Screens, Servo](Screens.md#servo), [Servo](Servo.md#servo-node-ports-as-the-target) |
| SERVO LIVE, SWEEP, RUDDER | drive a node port; a sweep 1.00Hz at most | [Servo](Servo.md#live-sweep-and-rudder-on-a-node-port) |
| SERVO TEST, LIMIT RUN, RUDDER AUTO | refuse ARM on a node target: `NODE S3: THIS SCREEN DRIVES LOCAL PORTS ONLY, USE SERVO NODE` | [Servo](Servo.md#servo-node-ports-as-the-target) |
| SERVO > KST, SERVO > HITEC | sessions on a node port; Hitec D series only | [Servo](Servo.md#programmers-on-a-node-port), [Nodes-servo](Nodes-servo.md#programmers-on-the-nodes-ports) |
| MOTOR & ESC > PROGRAM, ESC wire and YGE | program an ESC (electronic speed controller) on a node port | [Nodes-servo](Nodes-servo.md#esc-programming-on-the-nodes-ports) |
| OUTPUTS | board switch `BENCH IOMCU`, `SERVO NODE`; binds S1 to S9 | [Screens, Outputs](Screens.md#two-boards-the-servo-node) |
| Status band | `ARMED NODE`, `ARMED MOTOR + NODE`, `CONFIRM ON NODE`, `NODE RAIL ON`, `NODE PORT ON`, `NODE LOST` | [Screens, The status band](Screens.md#the-status-band) |
| SETUP > WIRELESS > SERVO NODE | link, ARM NODE (every role, the node's pass-through), SAFE NODE | [Screens](Screens.md#wireless-the-servo-node) |

## What a task takes

| Task | On the panel | On the node |
| --- | --- | --- |
| Bind a node port | OUTPUTS, segment `SERVO NODE`, a tap on S1 to S9, the node SAFE | the ACCEPT card's hold |
| LIVE, SWEEP or RUDDER | target `NODE S3`; the port's SOURCE BENCH (a tap on the PORT row); the node's rail and the port on (SERVO NODE > POWER, 2s holds); ARM's 2s hold | a hold taken on this link before; the ARM card's hold within 10s |
| TEST of up to 9 servos | SERVO NODE > TEST, `HOLD 2s: ARM + START` | a hold taken on this link before; the ARM card's hold within 10s |
| Read or write a KST or Hitec D servo | target `NODE S3`, CONNECT | the ACCEPT card's hold |
| Program an ESC | PROGRAM's ESC wire or YGE page, PORT `NODE S3`, CONNECT's 2s hold | the ACCEPT card's hold |
| Read all 9 servos | SERVO NODE > BUS, `HOLD 2s: READ ALL 9` | a hold taken on this link before |
| The node's pass-through, the rail and ports by hand | SERVO NODE's `HOLD 2s: ARM NODE`, or Arm node on SETUP > WIRELESS > SERVO NODE; then POWER's ONs, 2s holds | the ARM card's hold within 10s |

SERVO NODE's ONs (RAIL ON, a port's ON, a raise of the set point) are
taken only on a link that took a hold on the node's card. ARM on a SERVO
screen switches neither the node's rail nor a port on. A TEST run
switches the rail and its ports on after the node reads ARMED.

## Safety in short

- The node arms first, then the local bench. A run that needs the node
  while the local bench is ARMED is refused:
  `DISARM FIRST: THE SERVO NODE ARMS BEFORE THE BENCH`.
- STOP and every error switch both IOmcus to SAFE with every output off,
  and so do DISARM and the end of a run that holds the node.
- The node lost with an output live, its frames 500ms old, its channel
  stream 300ms old while ARMED, and a page tunnel session without an
  answer for 1000ms are errors of the panel.

[Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)
has the rules and the table of both IOmcus side by side.

## Current limitations

- Motor runs on node outputs (MOTOR & ESC's runs, THROTTLE, ESC STICK) are
  not available yet.
- SERVO TEST, LIMIT RUN and RUDDER AUTO drive local ports only.
- Classic Hitec servos (HS-5xxx, HS-7xxx) program on the panel's own
  ports only.
- No screen arms both IOmcus in one run: a local run joins a node that ARM
  NODE armed before.
- SERVO NODE's TEST and BUS tabs and SERVO LIVE, SWEEP and RUDDER ask no
  ACCEPT card. On a link that took no hold on the node's card they read
  the node's bindings as not read: TEST's START and READ ALL 9 are
  refused, and ARM reads `NODE S3: THE NODE'S OUTPUTS ARE NOT READ YET`.
  Opening OUTPUTS with the node on asks the card.
- Not measured on hardware: the radio's throughput at 20 channel packets
  a second, the time of a page tunnel job, the command's delay to a node
  servo (about 150ms after a local one at a 50ms connection interval,
  computed).
