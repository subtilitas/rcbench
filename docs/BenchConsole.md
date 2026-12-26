# The bench console

<sub>**English** · [Deutsch](BenchConsole-de.md)</sub>

The bench console reads and writes the IOmcu's link pages from command
lines. It is available only in debug builds, not in released images,
except the servo node(9x)'s console image, which a release carries as an
asset of its own ([below](#bring-up-of-the-servo-node9x)). Build
the IOmcu with `IOMCU_CONSOLE` to use its USB (Universal Serial Bus) serial
port. A station connected to that port can access the KST, SUPPLY, PROG,
HITEC and other pages described in [The link](Link.md), including pages
without a panel screen.

Every request goes through the same page handlers as a link request. The
same refusals apply: an ARM write while the arm latch is set, a KST or
HITEC command without its write key or with an incorrect check, a SUPPLY
ON without a heartbeat, and a transaction after a stop. The console has
the same permissions as the panel.

A console request does not count as link traffic or as a heartbeat, so it
does not prevent the link's silence failsafe from triggering after 200ms.
Operations that require a trusted heartbeat and an active link also
require a running panel: SUPPLY's ON, a KST session, every HITEC command
except ABORT and CLOSE, and ARM. Without a panel, these operations are
refused or stopped, as they are when a bench's panel stops.

The console can write what the panel can write, CONTROL included. A write
of ARM from the console arms the bank when every rule of the safety gate
lets it ([Safety](Safety.md)). A CLEAR written from the console releases
the arm latch and the failsafe as the panel's does; the link goes silent
again 200ms after the panel's last request. Use the console on a bench
with no propeller and the outputs secured, as for any bench work.

## Building it

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S firmware/iomcu -B firmware/iomcu/build-console -DIOMCU_CONSOLE=ON
cmake --build firmware/iomcu/build-console
```

The option is off by default. CI (continuous integration) builds the image
with it, checks the stacks of both cores, and fails when the default image
holds a console symbol. `IOMCU_CONSOLE` and `SENSE_TRACE` both read the USB
console; CMake refuses a build with both.

Built with ARM GNU 14.2 and pico-sdk 2.3.0, the console image is 17,444
bytes larger than the default image and holds 9,664 bytes more RAM
(random-access memory): 2,048 of them the output buffer, 960 the USB
transmit buffer of 1,024 bytes in place of the SDK's 64, 3,488 the signal
wire's pin driver and 1,536 its test's reply. Core 0's deepest
call chain is the default image's: the console keeps its work space in its
own state, not on the stack.

## Lines

A line ends with CR or LF and holds at most 160 characters; a longer line is
refused whole. Tokens are separated by spaces. Numbers are decimal or `0x`
hexadecimal. The console takes up to 64 characters a pass of the IOmcu's
main loop and prints no prompt and no echo.

Every reply is one line or more, each starting with one word:

| Word | Means |
| --- | --- |
| `data` | a read's registers, in hexadecimal |
| `ack` | a write taken; the registers as the page stored them |
| `nack` | a write or read refused, with the link's reason: `BAD_PAGE` (1), `BAD_RANGE` (2), `READ_ONLY` (3), `BAD_VALUE` (4), `NOT_ARMED` (5), `BUSY` (6) |
| `err` | the console did not understand the line, or the page did not answer |
| `page` | one line of `pages` |
| `hitec` | a hitec command and its report |

Output passes through a 2,048-byte buffer in whole lines, at the rate the
USB host or the panel over the link can receive it. Lines that do not fit
are dropped, followed by `err output full, N bytes dropped`.

## Raw pages

| Command | Does |
| --- | --- |
| `help` | the commands |
| `pages` | each page: number, registers, `rw` or `ro` |
| `r <page> <off> [n]` | read n registers, 1 to 32, 1 when left out |
| `w <page> <off> <v> [v ...]` | write 1 to 32 registers of 16 bits |

```text
> r 0x00 0 2
data page=0x00 off=0 n=2: 0x0004 0x002B
> w 0x2A 4 1 5000 1000
nack page=0x2A off=4: NOT_ARMED (5)
```

Lines typed are shown here after `> `; the console prints no prompt. The
first line reads the protocol version, 4.44. The second is SUPPLY's ON at
5000mV and 1000mA, refused because no panel sends a heartbeat. With a
panel running, the same line is taken:

```text
> w 0x2A 4 1 5000 1000
ack page=0x2A off=4 n=3: 0x0001 0x1388 0x03E8
```

The same commands can access the programming ports and start a KST
session. CMD 0x0041 is ENTER (1) on port 0 with bit 6 set; use the page's
current `SEQ` plus 1:

```text
> r 0x33 0 8
> w 0x32 26 5000 1000
> r 0x32 1 1
data page=0x32 off=1 n=1: 0x0000
> w 0x32 0 0x0041 1 0 0
> r 0x32 0 4
```

[The programming port for KST and Chaservo servos](LinkKST.md) has the
registers, the key and the check.

## Hitec

The `hitec` commands write the HITEC page
([The programming port for Hitec servos](LinkHitec.md)). Each stages the
page's registers 4 to 21, computes their check, reads `SEQ` and sends the
command with `SEQ` plus 1. It puts the write key 0x48A5 in every SEND and in
a LISTEN or POWER that answers. A command the page refuses is said at once:

```text
hitec SEND port=0 refused STOPPED
```

A command that starts an operation prints `hitec <op> port=<n> started`.
The report follows when the port finishes the operation. Commands that
leave the port free or open within their own frame, such as CLOSE or
CLEAR, print the report immediately. The report contains these lines,
with the last repeated for each received byte:

```text
hitec done state=<state> port=<n> flags=<flags> seq=<n> op=<op> count=<n> result=<result> refusal=<refusal>
hitec line pin=<pin> line=<line> rx=<pu|pre> bit_ns=<ns> lead_ns=<ns> span_us=<us>
hitec cap n=<n> full=<0|1> answered=<0|1> overflow=<0|1> aborted=<0|1> dec=<dec> rx=<rx> id=<id> value=<value> delay_ns=<ns> t_us=<us> window_us=<us>
hitec byte <k> <value> at_ns=<ns> framing=<0|1>
```

The names are the page's: the states, operations, results and refusals of
[The programming port for Hitec servos](LinkHitec.md#registers), and the
decoder results of `hitec_rx_t`. `hitec cap` and `hitec byte` come only
while the page holds a capture.

`hitec` and `hitec state` print the same report with `now` in place of
`done`:

```text
hitec now state=OPEN port=0 flags=RAIL ...
```

`flags=PRECHARGE` and `rx=` describe different states. `PRECHARGE` in
`flags` reflects register 23: the receive mode for the next OPEN of a
D series line. `rx=` on the `hitec line` line shows the mode selected by
the last OPEN. It remains available after CLOSE. Writing register 23
while a line is open can make the two differ, because the open line
keeps its mode until CLOSE. The panel writes register 23 at every link-up
and at every edit of Hitec D receive on the Hitec tab's MORE list:
every value set on SETUP is in force at once.

`lead_ns` runs from the lead's first edge to the release of the line: the
lead and every bit time sent. The lead is the one asked, or longer: the PIO
(programmable input/output) program sends whole words of 16 bit times, and
the bit times that pad the front of the stream to a word count as lead. A D
series read gives `lead_ns=559886`, at a bit time of 8.68us:

| Part | Bit times | Time |
| --- | ---: | ---: |
| Lead: 8 cycles and the 13 bit times of padding (88us asked) | 13.5 | 117.2us |
| 5 bytes of 10 bits | 50 | 434.0us |
| 1 released bit time before the receiver starts | 1 | 8.7us |
| `lead_ns` | 64.5 | 559.9us |

A D series write gives `lead_ns=705283`: 89.0us of lead, 70 bit times of
bytes and 1 released bit time.

| Command | Does |
| --- | --- |
| `hitec [state]` | the page, decoded, with the capture |
| `hitec open <port> c\|d [od\|pp] [pu\|pre]` | OPEN on port 0 to 3 (PROG PORT 1 to 4; 0 alone before protocol 4.26): classic or D series, open drain (the default) or push-pull. For the D series `pu` or `pre` first writes the receive mode, PULL-UP or PRECHARGE (register 23, [Receive mode](LinkHitec.md#receive-mode)); without either the OPEN takes the mode the page holds. Classic refuses both: a classic servo needs neither |
| `hitec close <port>` | CLOSE |
| `hitec abort <port>` | ABORT |
| `hitec clear <port>` | CLEAR, after a stop |
| `hitec send <port> [lead=<us>] [gap=<bits>] [window=<us>] [rx=<n>] [dec=<dec>] <byte>...` | SEND of 1 to 8 bytes |
| `hitec listen <port> window=<us> rx=<n> [answer=<byte>] [dec=<dec>]` | LISTEN |
| `hitec level <port> 0\|1 <us>` | LEVEL |
| `hitec power <port> mv=<mV> ma=<mA> off=<ms> window=<us> rx=<n> [answer=<byte>] [dec=<dec>]` | POWER: the supply off, held off, on at 4800 to 6000mV, and the LISTEN from the ON |
| `hitec c <port> <cmd> <p1> <p2>` | a classic command with its sum byte, 1 idle bit between bytes, a window of 1500us for 2 bytes, and the classic decoder when the command is one the module knows |
| `hitec d <port> read <id> <addr>` | a D series read: 88us of lead asked, driven low for 117.2us, 5 bytes, a window of 25,000us for 8 bytes, and the D series decoder |
| `hitec d <port> write <id> <addr> <value>` | a D series write: 88us of lead asked, driven low for 89.0us, 7 bytes, nothing received |

`<dec>` is `none`, `c:<cmd>`, `d:<addr>`, `l:<byte>` or `e:<byte>`. `e:`
is decoder 4 of protocol 4.47, the classic entry's two `+` in one
capture; `dec=ENTRY` in the capture line names it
([The classic entry in one transaction](LinkHitec.md#the-classic-entry-in-one-transaction)):

```text
hitec power 0 mv=5000 ma=1000 off=500 window=3000000 rx=2 answer=0x2B dec=e:0x2B
```

`more` as the last word of `send`, `listen`, `level`, `power`, `c` or `d`
sets bit 4 of the command (`MORE`, protocol 4.31): more steps of this write
follow. Put it on every step of a write to the servo's memory but the last,
for example a classic cell write before its balance, or a D series write
and its save before the reboot. While it stands, `flags=MORE`, an OFF the
panel writes to SUPPLY waits for the write's last step, 10,000ms after the
OFF at most ([An OFF during a write](LinkHitec.md#an-off-during-a-write)).
A step typed 10,000ms or more after the OFF goes to a servo whose supply
is off. OFF is also deferred during a SEND whose frame writes, and for 150ms
after it, even without `more`. OFF is not deferred during a read or a
LISTEN.

```text
hitec c 0 0x62 0x10 0x55 more
hitec c 0 0x62 0x1C 0xAA
```

Omitted options of `send`, `listen` and `power` default to 0: no gap,
no window, no received byte and no decoder. The exception is `answer`: if
omitted, no answer is sent; `answer=0` sends 0x00. A `lead=` left out still
leaves the front padding of the PIO words: a 5-byte D series SEND is
driven low for 117.2us with or without `lead=88`. `send` adds no sum
byte. The raw form of `hitec d 0 read 0 0x32`:

```text
> hitec send 0 lead=88 window=25000 rx=8 dec=d:0x32 0x96 0x00 0x32 0x00 0x32
```

The last byte is the low byte of the sum of every byte after the header
0x96: 0x00 + 0x32 + 0x00 = 0x32. The same frame with the sum byte 0xC8,
which counts the header, got no answer from a D485HW.

A D series line needs a pull-up on the board. Tested with a D485HW:
2.2kΩ from the signal wire to the servo supply, and every read is
answered; with the pad's pull-up alone the servo answers none
(`rx=SILENT`). [The programming port for Hitec servos](LinkHitec.md#the-way-in-and-out)
has the unknowns.

`hitec c` needs an open classic line and `hitec d` an open D series line.
On a line of the other family the console writes nothing and says so:

```text
err the line is classic; this command needs a D series line
```

A session by hand, classic, port 0:

```text
> hitec open 0 c
hitec OPEN port=0 started
hitec done state=OPEN port=0 ...
> hitec c 0 0x67 0 0
> hitec c 0 0x61 0x12 0
> hitec power 0 mv=5000 ma=1000 off=1000 window=2000000 rx=1 dec=l:0x2B
> hitec close 0
```

A D series read on port 0 with no pull-up on the signal wire:

```text
> hitec open 0 d pp pre
hitec OPEN port=0 started
hitec done state=OPEN port=0 flags=RAIL,PRECHARGE ...
hitec line pin=13 line=0x11 rx=pre ...
> hitec d 0 read 0 0x32
```

`pre` and `pu` write the register controlled by SETUP Hitec D receive
(the Hitec tab's MORE list). The panel writes it again whenever that row
is edited and whenever the link comes up.

A raw `w` of the HITEC page gets no report and no key; the
[worked example](LinkHitec.md#a-transaction-by-hand) writes one transaction
that way.

## The signal wire's pin driver

`ewline <gpio> tx|abort|rx` runs the pin driver of the ESC (electronic speed
controller) signal wire (`protocols/escwire/rp2350/ew_line.h`) on a free pin,
for a logic analyser with no ESC attached. It is not a page and has no key: it
sends fixed bytes, none of them a throttle signal, an erase or a program. It
refuses a pin the outputs, ports, supply, sensor bus or tone capture hold, a pin
that drives, and any pin while the bank is ARMED. A programming port that names
the pin holds it, so that port's PIN goes to 0xFFFF first: `w 0x33 4 0xFFFF` for
port 0, `w 0x33 4 13` to give GPIO 13 back. During a test the pin
is reserved: the pages refuse it. An ARM during a test closes the line at once
and answers `ewline armed`.

| Test | On the pin, in order |
|---|---|
| `tx` | parked 20ms; high 50ms; the first contact (17B at 52us a bit) 3 times, each followed by its 100ms wait; pull-up 20ms; 12B with 10 idle bit times, 520us, after the sixth; pull-up 20ms; `info` and LF at 38400baud and a 200ms wait; pull-up 20ms; 0x55 at 52us a bit into a pull-down; pull-up 20ms; 0x55 at 38400baud into a pull-down; parked 20ms; low 300ms; parked 20ms |
| `abort` | high 5ms; the first contact, cut 3ms after its start; parked 20ms; high 5ms; 0x55 into a pull-down; parked 20ms |
| `rx` | high 5ms; 3 times 0x55 and a 9B answer driven on the pad by the pin's overrides: at 52us a bit, with a low stop bit on the third byte and 2 idle bit times after it, at 38400baud; each followed by 5ms |

0x55 into a pull-down shows the release: the stop bit's rising edge, then the
pad falls 1 bit time later, when it stops driving. The `rx` test blocks the main
loop for its 9B, 4.7ms at 52us a bit.

```
ewline open gpio=13 bit_a=52000ns bit_text=26042ns
ewline capture n=9 bad_stop=0 aborted=0 overflow=0 match=1
ewline done gpio=13 start_max=216us poll_max=96us level_max=30us abort=53us
```

The last line gives the longest call of each kind in microseconds, here the
longest seen on the station at commit aeea917d
([what was seen](../protocols/escwire/README.md#on-a-chip-no-esc-attached)). A
load on the line, such as a servo's signal wire, reads low on the pull-up alone,
and a high pulse of 6.5us, 3.26us at 38400baud, shows before each frame's first
start bit. A test on such a line can end in `n=` values that do not match.

## The telemetry wire's pin driver

`oyline <gpio> tx|rx|cut` runs the pin driver of programming for YGE ESCs
(`protocols/openyge/rp2350/oy_line.h`) on a free pin, for a logic analyser
with no ESC attached. It is not a page and has no key: the one frame it
sends is a telemetry request (`TELE_REQ`, 12B, device 1), never a write. It
refuses a pin the same way as `ewline` and runs only while no other driver
test runs. An ARM during a test closes the line at once and answers
`oyline armed`.

| Test | On the pin, in order |
|---|---|
| `tx` | parked 20ms; listening 20ms; the request 3 times, each to its release and followed by 40ms listening; parked 20ms |
| `rx` | listening 5ms; the request driven on the pad by the pin's overrides; listening 5ms; the request again with a low stop bit on its fifth byte and 2 idle bit times after it; listening 5ms; parked 5ms |
| `cut` | listening 5ms; the request, parked 0.5ms after its start; parked 20ms; listening 5ms; the request to its release; listening 5ms; parked 20ms |

Parked is an input with its pull-down, listening an input with its pull-up.
Each `rx` feed blocks the main loop for its 12B, 1.04ms.

```
oyline open gpio=13 bit=8680ns div=81+97/256
oyline feed n=12 framing=0 match=1 crc_ok=1
oyline feed n=12 framing=1 match=1 crc_ok=1
oyline done gpio=13 sent=0 dropped=0 rx=24 framing=1 full=0 tx_max=<t>us rx_max=<t>us park=<t>us out_max=<t>us
```

`match` compares the bytes taken with the bytes fed; a low stop bit leaves
the data as fed, so `match` and `crc_ok` stay 1. The last line counts the
requests sent, the requests dropped after a line held low, the bytes
received, the bytes with a low stop bit and the buffer fills, then gives
the longest call of each kind and the longest time from a hand-over to its
release, in microseconds. Those times are not known before the station
step H1 ([OpenYGE](OpenYGE.md#92-pin-driver)).

## The logic analyser

The console build of the logic analyser image (`rcbench-iomcu-la`, built
with `-DIOMCU_CONSOLE=ON` beside the console image) answers `la`,
`la pins`, `la arm ...`, `la stop`, `la clear` and `la dump`
([Console commands](LogicAnalyser.md#console-commands)). The normal
images have none of them. The LA drives no pin. `la arm` runs with no
update session or trial image. Each selected pin becomes a plain input
and returns as found. A non-zero ARM written to CONTROL ends a capture at
once and keeps its data (`la done end=armed`).

```
la arm 13,14 trig=uart:13:19200:55AA pre=10%
la armed mode=edge pins=13,14 span=13-14 buf=393216B max_events=8192 res=1us trig=uart:13:19200:55AA pre=10% pull=none timeout=10000ms
la trig t=1234567 event=819
la done end=full events=8192 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
```

The capture stays in the IOmcu's RAM until the next `la arm`, `la clear`
or a restart. `la dump` writes it in hex, 32B a line, at the pace of the
console's output: the 40,960B of this capture take 1,280 lines.

## The ESC settings page

`esc` accesses [the ESC_WIRE page](LinkEsc.md) with the same frames as the
panel. The same checks and refusals apply. Like other pages that require
a heartbeat, it requires a running panel alongside the console. None of
its commands writes to an ESC. It is absent from released images.

```
esc
esc open slot <n>
esc open port <n>
esc enter mv=<mV> ma=<mA> [hold=<ms>] [off=<ms>]
esc enter hand [hold=<ms>]
esc done|read|leave|stop|abort|clear|close
```

SWITCHED takes `mv` and `ma` with no default; `hold` and `off` default to 3000ms. Each command
answers one line:

```
esc state=2 op=1 result=2 ref=0 flags=0x0008 line=0 gpio=5 ses=0 fw=0 layout=0 why=0 t=52ms
```

`state`, `result`, `ref`, `flags` and `line` are the registers of
[its page](LinkEsc.md#registers); `ses` is the session's last result.

## The YGE page

`yge` accesses [the YGE_PROG page](LinkYge.md) of programming for YGE ESCs
with the same frames as the panel. The same checks and refusals apply. Like
other pages that require a heartbeat, it requires a running panel alongside
the console. ENTER carries the key a panel sends at the end of its 2s hold.
None of its commands writes to an ESC. It is absent from released images.

```
yge
yge open port <n>
yge enter mv=<mV> ma=<mA> [boot=<ms>]
yge enter hand [boot=<ms>]
yge done|read|leave|stop|abort|clear|close
```

SWITCHED takes `mv` and `ma` with no default; `boot` defaults to 5000ms.
`done` is HAND_DONE. Each command answers one line:

```
yge state=2 op=1 result=2 ref=0 flags=0x0008 line=0 gpio=13 port=0 ses=0 guard=0 entries=0 reads=0 type=0 fw=0 t=52ms
```

`state`, `result`, `ref`, `flags` and `line` are the registers of
[its page](LinkYge.md#registers); `ses` is the session's last result and
`guard` the guard's last refusal; `entries`, `reads`, `type` and `fw` are the
read copy's. Station step H1 ([OpenYGE](OpenYGE.md#8-open-measurements)) runs
`yge open port 0`, `yge enter hand` on an empty line, then `yge stop`, then a
link cut.

<a id="the-rsn9-carriers-bring-up"></a>

## Bring-up of the servo node(9x)

The console image of board 4 carries the words `rsn9 ...` for the first
power-up of a servo node(9x) (`firmware/iomcu/src/rsn9_console.c`). Unlike
the other console images it enables the IOmcu's watchdog: the rail enable
takes RAIL_EN high only with the watchdog running (rule F10 of the servo node(9x)
integration notes, section 10.1).

```bash
cmake -S firmware/iomcu -B firmware/iomcu/build-rsn9-console \
  -DIOMCU_BOARD=rsn9 -DIOMCU_CONSOLE=ON
cmake --build firmware/iomcu/build-rsn9-console
```

The build's files are named `rcbench-iomcu-rsn9-console-install.uf2`,
`rcbench-iomcu-rsn9-console.uf2`, `rcbench-iomcu-rsn9-console-pt.uf2`,
`rcbench-iomcu-rsn9-console.bin` and `rcbench-iomcu-rsn9-console.elf`. A
release carries them as `rcbench-iomcu-rsn9-console-vX.Y.Z.zip`, signed
like the other images; the web flasher offers the install image in
Advanced only. This is the one released console image: any host on the
carrier's USB port writes every link page through it, CONTROL and ARM
included, with no confirmation on the carrier
([Safety: The servo node(9x)'s console image](Safety.md#the-servo-node9xs-console-image)). CI
holds the console image to its words and the servo node(9x) release image to no
console word; a `_Static_assert` in `main.c` fails a servo node(9x) build that
would leave the loop watchdog off, and the rail enable reads
WATCHDOG_CTRL_ENABLE before it takes RAIL_EN high.

| Line | Does |
| --- | --- |
| `rsn9 status` | the controller's state and last failure, VIN, RAIL, RAIL_EN, the cut, the heartbeat, CRIT_N, TPS_INT_N, the PD contract, IOUT_LIMIT, the port check and the last measured times |
| `rsn9 status kv` | the same as one line of key=value pairs, at most 197 bytes with its LF, as the release image prints it every 500ms ([The USB status line](Link.md#the-usb-status-line)) |
| `rsn9 scan` | probes 0x08 to 0x77: on I2C1 with a one-byte read, on I2C0 with a one-byte write of register pointer 00h through core 1's sensor queue (a read without a pointer would read the INA3221 register the rail controller last named, and a read of Mask/Enable clears its flags); names each address that answers; an expected address that is silent is marked |
| `rsn9 adc` | VIN_SENSE and RAIL_SENSE as counts and in mV, the ADC_AVDD in use and the cutoff counts of 8.0V and 9.0V |
| `rsn9 adc avdd <mV>` | sets the measured ADC_AVDD, 3160 to 3420mV, until the next restart: VIN, RAIL and both cutoffs are worked out for it |
| `rsn9 rail <V>` | POWER: `PORT_WANT` 0, `RAIL_MV`, then `RAIL` 1; 0.8 to 8.4, for example `rsn9 rail 5.0` |
| `rsn9 rail off` | POWER: `RAIL` 0 |
| `rsn9 port <1-9> on` | POWER: `PORT_WANT` with that port alone |
| `rsn9 port <1-9> off` | POWER: that port's bit cleared |
| `rsn9 test f7` · `f8` · `f9a` · `f9b` · `ports` · `all` | runs that start-up test at 5.0V with every port off, then switches the rail off and prints pass or FAIL with the measured times |

`rail` and `port` write the POWER page through the page's own rules
([Link: POWER on board 4](Link.md#power-on-board-4)): a live heartbeat, so
the display runs the servo node firmware, a chip of the A4 stepping, the
port switches, and no throttle output on the port. A refused write prints
`nack POWER` with the reason. `test` takes the same rules and also the
bank SAFE and `RAIL` 0; a refusal prints `rsn9 test refused`. `rsn9 rail off`, a lost heartbeat
and a STOP end a test run with the rail off; `rsn9 rail <V>` is refused
while one runs. After a test that fails without holding, `rsn9 rail <V>`
is refused with the failure's reason until `rsn9 rail off` clears it. A
gate test that fails holds the controller until the IOmcu restarts.

The steps, in order, with no servo connected and a bench supply on VIN
(J302) of 12.0V, current limit 1A:

1. Load the console image. The boot line reads `rsn9, RP2350 revision 3,
   boot ROM 4: A4 or later; port switches fitted`.
2. `rsn9 adc`. Measure +3V3 at the RP2354B's ADC_AVDD with a meter and
   enter it: `rsn9 adc avdd 3305`. VIN then reads within 1.5% of the
   meter at J302, RAIL under 100mV. The cutoff counts are 1235 and 2763
   at 3310mV.
3. `rsn9 status`: state OFF, RAIL_EN low, cut 0x00, CRIT_N high,
   SW_FITTED fitted.
4. `rsn9 scan` with RAIL_EN low: I2C0 answers at 0x08 (HUSB238) and 0x40,
   0x41, 0x42 (INA3221), and at 0x45 or 0x44 with the J826 module fitted.
   I2C1's lines do not move, or 0x75 is silent: its pull-ups hang on the
   converter's supply, which is off.
5. Plug in the display with the servo node firmware. `rsn9 status` reads
   heartbeat running.
6. `rsn9 test f7`: pass, ack 10ms or less, fall to 1.0V within 20ms
   (10.5ms expected).
7. `rsn9 test f8`: pass, fall to 1.0V within 251ms of the pause request
   (211ms monostable at most, 20ms fall, 20ms link). The heartbeat comes
   back after the 300ms pause.
8. `rsn9 test f9a`: pass, RAIL 4500mV or more after 50ms with OE 0 and
   DISCHG 0.
9. `rsn9 test f9b`: pass with a fall within 20ms, or `skipped` when no
   port reads over 2mA: the INA3221 alerts only on a reading over its
   limit, and the format of a limit under 0A is open (SBOS576C).
10. `rsn9 test ports`: pass, found 0x1FF, each port on near 5000mV and off
    under 500mV after 4ms.
11. `rsn9 rail 5.0`, then `rsn9 status`: RUN after the first start's
    tests, RAIL within 10% of 5000mV. With the rail running `rsn9 scan` finds 0x75 on I2C1.
12. `rsn9 port 1 on`, a servo on port 1, `rsn9 port 1 off`, and so on for
    each port, then `rsn9 rail off`.
13. The display switches the rail as well, with the panel linked to the
    servo node: a 2s hold on `HOLD 2s: RAIL ON` writes `RAIL` 1 at the
    `RAIL_MV` in force (5000 after a restart), and the rail strip reads
    `RAIL ON 5.00V`; a press on `RAIL OFF` writes `RAIL` 0. Each port's
    channel view switches its `PORT_WANT` bit the same way. A refusal
    shows in the display's band for 3s
    ([The servo node's screen](Nodes-servo.md#the-rail)).

Then the checks of the integration notes' list of figures not known,
with a scope and a meter:

- I2C0 at J826 with the module fitted: the low level of SDA and SCL stays
  under 0.4V (the HUSB238's VIL). Not measured on hardware.
- I2C1's high level at TP406 with the rail running: about 3.84V.
- +3V3 while RUN is held low and the rail runs: how far the converter's
  supply lifts it through D406. Not known.
- VIN current with a 6S-level supply on J302 and no USB source: whether
  the HUSB238 discharges VIN. Not known.

## Over the link, with no USB on the IOmcu

Debug builds only. No released panel image holds the relay. Of the IOmcu
images, only the servo node(9x) console image is released; its CONSOLE page (0xE0)
answers on its link to the display as on any console image.

A panel built with `RCBENCH_PANEL_CONSOLE` relays its UART0 and
USB-Serial-JTAG serial ports to an IOmcu built with `IOMCU_CONSOLE`. It uses
the link's CONSOLE page (0xE0). Commands run on the IOmcu with the same
behaviour and refusals as on USB, including `ewline` and other commands
that drive lines. The IOmcu's USB connection remains usable.

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S firmware/iomcu -B firmware/iomcu/build-console -DIOMCU_CONSOLE=ON
cmake --build firmware/iomcu/build-console
cp firmware/iomcu/build-console/rcbench-iomcu.bin firmware/panel/iomcu-console.bin
idf.py -C firmware/panel -B firmware/panel/build-console \
    -D RCBENCH_PANEL_CONSOLE=ON -D RCBENCH_IOMCU_BIN=iomcu-console.bin build
```

The panel carries that image. An IOmcu running another build answers the build check as different, so UPDATES offers the image, with the version number the same: `Same version number, but a different build.` After the update the check finds the same build and offers nothing. A panel that carries a released image offers that one back to a console IOmcu in the same way. An rbmod carrier needs its own console image, built with `-DIOMCU_BOARD=rbmod`, in `RCBENCH_IOMCU_RBMOD_BIN`. A panel built with the option and no image offers nothing.

| Line | Means |
| --- | --- |
| `console: link up t_ms=<ms>` | the link came up, in the panel's time from its start |
| `console: link down t_ms=<ms>` | the link went |
| `console: the IOmcu has no console. Take the update UPDATES offers, or flash a build with IOMCU_CONSOLE=ON` | the page answered `BAD_PAGE`; said once, and the panel looks again every 5000ms |
| `console: the IOmcu's output restarted at <n>, expected <m>` | the output's place moved: the IOmcu started again |
| `console: no pass from t_ms=<a> to t_ms=<b>: the link was not followed` | no control pass reached the relay for 1500ms or more, as during an IOmcu update: a link down or up between the two times has no line |
| `err no link: line dropped` | a line with the link down |
| `err line lost: the link went down inside it` | the link went while the line was going over |
| `err line lost: the IOmcu restarted inside it` | the IOmcu started again while the line was going over |
| `err no answer: line lost` | a chunk of the line had no answer |
| `err the IOmcu has no console` | a line, and no page to send it to |
| `err line longer than 160 characters` | the line is refused whole |
| `err line dropped: 8 lines wait` | a line while 8 wait for the link |
| `err panel buffer full, <n> bytes dropped` | the panel's own 4,096-byte buffer had no room, as when a serial host stops reading and the IOmcu starts again |

The relay's own messages never interrupt an IOmcu line. A window may end
within a line, so the panel buffers the IOmcu line until its LF, up to
256 bytes. The relay's message is sent first. A longer IOmcu line is sent
in parts; a relay message after a split starts a new line. If the IOmcu
restarts with a line incomplete, the panel adds an LF to that line before
sending the `restarted` message.

The panel detects the page by reading it. There is no capability bit or
protocol minor version for this page. An IOmcu without it answers
`BAD_PAGE`, as it does for any unsupported page.

### Bluetooth LE: `ble scan`

A line that starts with the word `ble` stays on the panel and does not go
to the IOmcu. The panel holds each typed line until its end for this.
`ble scan` starts Bluetooth LE when it has not started ([The ESP32-C6 radio,
Bluetooth LE through the ESP32-C6](C6.md#bluetooth-le-through-the-esp32-c6)),
waits for the host's sync, and runs one active scan of 10,000ms with the
controller's duplicate filter on: a device that advertises every 256ms
appears once in the scan. Another `ble` line prints the commands.

| Line | Means |
| --- | --- |
| `ble: starting Bluetooth LE; the scan follows the sync` | the first `ble scan` since the panel started |
| `ble: scan for 10000ms` | the scan started |
| `ble: adv <address> type <n> rssi <n>dBm evtype <n> data <hex>` | one device: its address with the most significant byte first, its address type (0 public, 1 random), the signal strength, the report's event type (0 connectable advertising, 4 scan response) and the advertising data in hexadecimal |
| `ble: scan done: <n> reports, reason <n>, <n> events dropped since start-up` | the scan ended; reason 0 is its end after 10,000ms |
| `ble: no scan: no link to the C6` | the C6's link failed |
| `ble: no scan: no sync` | the host had no sync within 3,000ms; the host keeps trying, and a later `ble scan` scans once it has synced |
| `ble: no scan: <error>` | NimBLE refused the scan; `ESP_ERR_INVALID_STATE` while the IMU scans or connects, as NimBLE runs one such procedure at a time |
| `ble: a scan is under way` | a `ble scan` while one waits or runs |
| `ble: commands: ble scan, ble controller` | any other line that starts with `ble` |

`ble controller` sends the C6's controller init and enable requests again,
on the console's task. Each is answered or ended by esp_hosted after
5,000ms, so the console waits up to 10,000ms. The `ble` lines of the
requests follow ([The ESP32-C6 radio, Bluetooth LE through the
ESP32-C6](C6.md#bluetooth-le-through-the-esp32-c6)).

| Line | Means |
| --- | --- |
| `ble: the C6 controller init and enable requests, up to 10s` | the requests start |
| `ble: controller requests: sent, see the ble lines` | both requests went |
| `ble: controller requests: Bluetooth LE is not started or still starting` | before the first start, or while its start task runs; nothing is sent |

### Label printer: `print`

A line that starts with the word `print` stays on the panel; the frame
task runs it. The printer is the one bound in SETUP's `prn_ble`
(`shared/ui/include/label/print_ctl.h`).

| Line typed | Does |
| --- | --- |
| `print` | prints the view: the printer, phase, error, link, roll, labels left, MTU, frames sent; the driver's id and version, or `none: NO PRINTER FILE`; then one line per printer the last scan found with the id of the file it matched, and `no printer file matches, n devices heard` after a scan that listed none |
| `print test` | asks for the test label: the code of `RCBENCH TEST`, `RCBENCH`, the version, the roll |
| `print id <id>` | asks for the label of a servo id, with SETUP's DUT NAME |
| `print query` | reads the roll and the label counter, prints nothing |
| `print scan` | scans 10s for the printers the printer files match (the T50M Pro: addresses `A4:93:40:...`); `print` lists them |
| `print stop` | ends the request in work: STOP_PRINT after START, `PRINT STOPPED` |
| `print bind <address>` | keeps `A4:93:40:30:FA:71` in `prn_ble`, ` P` added when no type follows, and asks a save; a random address (` R`) is refused |
| `print unbind` | clears `prn_ble` and `prn_name` |
| `print files` | lists every printer file: built in or card, its file name, id, name and version and `in force`, or its refusal `E07 line 12`; the count of files not read (E31) |
| `print rescan` | reads `BENCH/PRINTER/CONF` again, then takes the driver `prn_drv` names ([Printers.md](Printers.md)) |

A request while one is in work is refused; a scan also while one runs. The `print` lines of the
`blec` task follow each change of phase:

| Line | Means |
| --- | --- |
| `print: request <kind> taken` | the controller took the request: 1 label, 2 test, 3 query, 4 stop, 5 scan |
| `print: linked to <printer>: connect <ms>ms, set-up <ms>ms, MTU <n>, <n> attempts` | the link is up and the roll is being read |
| `print: roll <w>x<h>mm gap <g>mm, <n> left: building` | the roll is read; the layout starts |
| `print: block of <n> bytes taken` | the heap block, PSRAM first; `refused` ends with `NO MEMORY` |
| `print: built in <ms>ms: <n> buffers, stream <n> bytes` | the stream is built; the job starts |
| `print: <n> frames sent, <ms>ms after the request` | BUF_FULL went; the printer prints |
| `print: done in <ms>ms: <n> left` | printed or read; `, after a reconnect` when the link dropped during the job |
| `print: failed after <ms>ms: error <n> (<text>)` | the request ended with the error's English text |

### Rates

The relay performs at most one exchange per control pass, after the
panel's own polling. A pass takes 5ms when no other work delays it. The
relay performs no exchanges while an IOmcu update holds the link. The
table is calculated from the frames with a pass of exactly 5ms.

| Traffic | Frames | Rate |
| --- | --- | --- |
| A look at rest | 2 every 50ms | 40 frames/s |
| A window of output, 28 bytes in 14 registers | 5, a request and 4 replies of 4 registers | one pass |
| Its acknowledgement | 2 | one pass |
| Output, sustained | 7 for each 28 bytes, 2 passes | 2,800 bytes/s, 700 frames/s |
| Input, 6 bytes a chunk | 2 for each chunk, one pass | 1,200 bytes/s, 135ms for a line of 160 characters |

A window is one read of 16 registers, the most a read asks for: 4 reply frames fit the panel's TWAI receive FIFO ([The link](Link.md)). The page stays 32 registers wide, and the registers past the window read 0, so a panel built for 60-byte windows still reads it. This panel takes a window of up to 60 bytes from an IOmcu console build older than protocol 4.35 and reads it as 32 registers in one exchange.

The station measured output of 2,856 to 3,510 bytes/s with a 60-byte
window, which this build does not use. With `help` sent at 6/s to 30/s,
each window took 17ms to 21ms, compared with the calculated 10ms. The
control task waits 5ms after each pass's work (`vTaskDelay`), so a pass
takes 5ms plus the time for its exchanges: the panel's polls and the
window's frames. Their individual contributions are not measured. At the
same 17ms to 21ms per window, a 28-byte window would give about 1,330 to
1,650 bytes/s; this is not measured. A window and its acknowledgement
require 2 passes. After the last window of a burst, the next poll can be
up to 50ms later.

At 1Mbit/s a frame of 8 bytes takes about 150us, so sustained output at the calculated rate takes about 11% of the bus. At 1,330 to 1,650 bytes/s the 2,048-byte buffer empties in about 1.2s to 1.5s. Output faster than that for longer than that buffer lasts loses whole lines, the IOmcu's own 3s lines included; the next line says `err output full, N bytes dropped` as it does on USB. Output is also held back when the panel's own buffer of 4,096 bytes has under 412 bytes free, as when a serial host stops reading.

The IOmcu retains a window until it is acknowledged. A lost reply
therefore requires another read but loses no bytes. An unanswered exchange
blocks the control pass for up to 1000ms, as other panel exchanges do; the
heartbeat continues.

### What it does not change

The commands reach the pages through `link_dev_apply()`. A request from the console is not link traffic: it does not hold the silence failsafe off. The frames of the CONSOLE page are requests of the panel, like its polls, and stop when the panel stops. The panel's own modules keep writing: the supply link, `hitec_link`, `kst_link`, `esc_link` and the 50ms write of ARM and THROTTLE can overwrite what a console `w` wrote to the same registers. A console write of ARM reaches the page, and the panel's next 50ms write overwrites it with the panel's own arming state.

At IOmcu start-up, output waits in the 2,048-byte buffer for a USB host or
a panel, up to the buffer's capacity. The first line,
`rcbench-iomcu: firmware 0.24.1-rc7, protocol 4.50`, names the build and is
said once; the line after it, `rcbench-iomcu: reset ...`, gives the cause of
the start and repeats every 3s; the line after that, `rcbench-iomcu: boot ...`, gives the boot ROM's
record of that boot ([Bringup](Bringup.md#why-the-iomcu-last-started)). A line from the panel is processed as a whole without changing a
partially typed USB line. When both a USB host and a panel are connected,
output follows the slower reader. A USB host that leaves the port open
but stops reading also holds back output.

## The angle node's raw samples: `ang raw`

The node firmware in the ANGLE role (`firmware/node/main/sensor/node_ang.c`)
answers `ang raw` on its USB serial console. It prints the next 20
batches, one 20ms frame each, as read from the QMI8658: FIFO_SMPL_CNT as
words and bytes (2 bytes a word), FIFO_STATUS, the bytes read from
FIFO_DATA, each sample in mg in the chip's axes, and the guard's verdict
(`ok`, `|g| out`, `axis`, `empty`). A batch that came from the
acceleration registers says `registers`; a count that was not whole
samples says `FIFO reset`. The last line counts the FIFO resets and the
batches kept from CALIBRATE since the start. The 20 batches take 400ms;
after 2s the command prints what it has.

```text
ang raw
batch 0: count 15 words (30 bytes), status 0x10, read 30 bytes, 5 samples, ok
  -3 4 1001 mg
  -2 3 1000 mg
  ...
20 of 20 batches; FIFO resets 0, batches kept from CALIBRATE 0
```

## Limits

- The console reads nothing while the IOmcu writes flash: a line typed then
  waits in the USB buffer.
- The output buffer holds 2,048 bytes. A report of 16 received bytes takes
  about 1,100.
- A pass hands the USB port as many bytes as its transmit buffer has free,
  at most 400, and never waits for the host. A line longer than that leaves
  in pieces over several passes; its rest goes first. Any line up to the
  longest, 200 bytes with its LF, leaves with the SDK's 64-byte buffer as
  well.
- The IOmcu's own lines, `rcbench-iomcu: ...` every 3s and after a flash
  write, go through the same output in this build: they come after the
  line before them, never inside it, and end with LF alone. The 3s report
  hands one line a pass to that output.
- `shared/outputs/page_console.c` holds the rules and
  `test/host/test_page_console.c` tests them against a model of the HITEC
  page's driver.
