# The Bluetooth IMU

<sub>**English** · [Deutsch](IMU-de.md)</sub>

The Bluetooth IMU (inertial measurement unit) is a WitMotion BWT901CL angle
sensor placed on a control surface. It sends its angle over Bluetooth LE
(Low Energy, BLE) to the panel. The board's ESP32-C6 runs the BLE
controller; the ESP32-P4 runs the host, NimBLE, over the SDIO (Secure
Digital input/output) link that Wi-Fi uses too. The sensor needs no wire to
the panel, no pairing and no PIN.

The reading is a measurement, not a protection. It becomes stale 300ms
after the last angle frame. A servo run tolerates a gap of up to 300ms
once per 10s, as it does with the AS5600
([Servo procedures](Servo.md)). Changing ANGLE SOURCE gives SERVO the new
source's state in the next display frame: the IMU reading, valid or not,
or no AS5600 reading until the next reading from that sensor.

If an incoming angle frame ends a stale period before the next display
frame, SERVO still receives the stale state. A stale reading timestamped
300ms after the previous angle frame is delivered before the new reading.

The angle node is the other angle source over Bluetooth LE: with ANGLE
SOURCE NODE its frames go through an IMU model of their own, the same
filter, still time, stale time and settle rule as this page's, with the
node's settings (NODE AXIS X or Y, NODE SIGN, NODE FILTER, NODE SETTLING
TIME 0.5s, NODE PRECISION 0.10°;
[Servo procedures](Servo.md#the-angle-node-as-the-angle-source)). The
node sends no yaw, so RUDDER AUTO's refusal of AXIS Z below has nothing to
refuse there.

WitMotion, BWT901CL and HC-06 are names of their makers' products, ISSC and
Microchip are names of their owners, and Bluetooth is a trademark of its
owner. rcbench is independent: it is not affiliated with, endorsed by or
sponsored by them. The names say which devices and which service the panel
talks to.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

| Part | Where |
| --- | --- |
| the BLE central: scan list, connect, GATT (generic attribute profile) discovery, subscribe, writes, retries; the IMU's link runs its ISSC profile | `protocols/bleuart`, no radio code |
| the hub: the panel's BLE clients on one host, events routed to each, one scan or connect at a time | `protocols/bleuart/bleuart_hub.c` |
| the sensor's frames and commands | `protocols/witmotion`, no pin driver |
| the reading: angles, the low-pass filter, zero, still time, rate, battery, age | `shared/bench/imu.c` |
| the sensor's side: the reading, its commands, the calibration, the gaps, the handout to SERVO; no radio | `shared/ui/wireless/imu_sensor.c` |
| the BLE link: the central for the IMU, its devices, errors and the C6's version in the view's types | `shared/ui/wireless/imu_ble.c` |
| the controller: joins the link and the sensor's side, the link state, the view | `shared/ui/wireless/imu_ctl.c` |
| the view and the commands the screens share | `shared/ui/wireless/imu_view.c` |
| SETUP > WIRELESS > IMU: the scan, the bind, the live rows, ZERO, CLEAR ZERO, CALIBRATE and the settings | `shared/ui/wireless/wireless_imu.c`, `shared/ui/wireless/wireless_pane.c` |
| the `blec` task: every client's events in and actions out through the hub, every 5ms | `firmware/panel/main/panel_blec.c` |
| the IMU's side of that task and the frame task's glue | `firmware/panel/main/panel_imu.c` |
| NimBLE's start, its calls and its callbacks | `firmware/panel/main/panel_ble.c` |

## Start

The first IMU ON (SETUP > WIRELESS > IMU, or SEARCH FOR IMU in SERVO's
ANGLE SOURCE list with the IMU off, and
at power-up with IMU stored ON) starts Bluetooth LE: the C6's link, the host task `nimble_host` and the
wait of 3,000ms for its sync ([The ESP32-C6 radio, Bluetooth LE through the
ESP32-C6](C6.md#bluetooth-le-through-the-esp32-c6)). It stays until
the panel restarts; IMU OFF ends the scan and the link only. The C6's link
takes up to about 25s on a C6 that does not answer. A failed link holds the
C6 in reset until the panel restarts: Wi-Fi and Bluetooth are off.

| State | Meaning |
| --- | --- |
| STARTING BLUETOOTH | the start runs |
| NO BLUETOOTH ON C6 | the host has no sync with the C6; it keeps trying, and a late sync clears the state |
| C6 FAILED: RESTART | the C6's link failed |
| NO SENSOR BOUND | Bluetooth runs, no sensor is bound |
| SCANNING | a scan runs |
| CONNECTING | a connect or its GATT steps run, also after a drop |
| BOUND | subscribed and no angle frame yet; or the bound device is not a WitMotion sensor |
| CONNECTED 50Hz | angle frames within 300ms, at the rate shown |
| NO FRAMES | subscribed, the frames stopped |

## Scan and bind

Scan for sensor (SETUP > WIRELESS > IMU) opens SEARCH and runs an active
scan of 10,000ms with the controller's
duplicate filter. A device is listed when its advertising data has the
16-bit UUID 0x18F0 or the ISSC Transparent UART service's 128-bit UUID;
every other device is counted as hidden. 0x18F0 is not a Bluetooth SIG
assignment, so the connect checks the service. The list holds 8 devices,
strongest first: name, address and RSSI (received signal strength
indication), for example `HC-06  -50dBm`, the address under the bound
one's name on SEARCH's card. SEARCH counts the devices it heard and did
not list, `4 OTHER DEVICES HIDDEN`. The sensor's radio advertises the name
`HC-06`.

Scan for sensor stands while the IMU is on. While Bluetooth LE starts,
its value reads `STARTING BLUETOOTH` and the scan goes out once Bluetooth
LE runs. Without sync with the C6 (`NO BLUETOOTH ON C6`) and on a failed
C6 the band reads `NO SENSOR SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL` and no scan
starts. SERVO's SEARCH FOR IMU switches IMU ON in SETUP (saved) when it is
off and waits the same way. A scan that waits for Bluetooth LE ends
without scanning when the start ends in `NO BLUETOOTH ON C6` and when the
bench switches to ARMED.

While the bench is ARMED, Scan for sensor, SEARCH's SCAN AGAIN and SERVO's
SEARCH FOR IMU start no scan and the band reads `NO IMU SCAN WHILE ARMED:
SWITCH TO SAFE FIRST`. The same holds while an arm waits: from the end of
the ARM hold to the IOmcu's first ARMED report SEARCH opens, no scan runs
and the band reads the same text. A scan that runs at the switch to ARMED is stopped; the
list keeps what it heard until then. The Dial's and the nodes' scans
follow the same rule ([Dial](Dial.md)).

A tap on a row of SEARCH opens its bind question, and BIND binds that
sensor at once; BIND binds nothing while the calibration runs or
Bluetooth LE starts, `NO BIND NOW, THE CALIBRATION RUNS OR BLUETOOTH STARTS: WAIT`. SETUP keeps its address with the
address type, `00:0C:BF:08:19:29 P` (public) or `... R` (random), as
`imu_ble`, and its name as `imu_name`, 23 characters, and asks for a save.
The save goes to nvs at the next frame with the bench SAFE and no supply
on or starting.
IMU OFF keeps the bind; at IMU ON after a restart the panel connects to it
without a scan. A new bind replaces it, and SEARCH's `HOLD 2s: UNBIND`
clears `imu_ble` and `imu_name` with a save asked, which ends the link. An HC-05 binding is not
carried over; scan and bind once. The HC-05's key `imu_addr` is erased
from nvs at the first start.
Binding another sensor replaces the one before. A scan while a sensor is
connected keeps the link; a scan while a connect is pending cancels it,
and the connects go on after the scan. A connected sensor does not
advertise, so no scan lists the bound one while it holds the link (BOUND,
CONNECTED or NO FRAMES). A scan that lists nothing then reads `NO OTHER SENSOR FOUND: SWITCH THE OTHER ONE ON` in the IMU entry's Last error row and `NO OTHER IMU
FOUND` on SERVO's ANGLE SOURCE list, the bound sensor's row above it.

SERVO's ANGLE SOURCE list, from RUDDER's and RUDDER AUTO's ANGLE rows,
lists the same sensors and binds the same way: a pick binds the sensor,
switches IMU ON and sets ANGLE SOURCE to IMU. Its SEARCH FOR IMU switches
IMU ON when it is off and starts the scan once Bluetooth LE runs
([Servo procedures, Angle source](Servo.md#angle-source)).

## The link

| Step | Time limit | Fails as |
| --- | ---: | --- |
| connect to the bound address, interval 30 to 50ms, latency 0, supervision timeout 4,000ms, connect scan 30ms in every 60ms | 5,000ms | NO CONNECTION, again after 7,000ms for a failure the host reports (HCI 0x3E among them), after 1,000ms for the time limit; each further connect without an answer waits twice the gap before, up to 30,000ms, until a scan, a bind or a link starts it over |
| find the ISSC service 49535343-FE7D-4AE5-8FA9-9FAFD205E455 | 5,000ms | NOT A WITMOTION SENSOR, no retry until a new bind or IMU OFF and ON |
| its characteristics: 1E4D with NOTIFY, 8841 with WRITE or WRITE NO RESPONSE | 5,000ms | NOT A WITMOTION SENSOR |
| 1E4D's CCCD (client characteristic configuration descriptor) | 5,000ms | NOT A WITMOTION SENSOR |
| MTU (maximum transmission unit) exchange, 247 asked | 5,000ms | logged only |
| subscribe: 0x0001 to the CCCD | 5,000ms | NO CONNECTION, again after 1,000ms |
| read 6DAA once, logged | 5,000ms | logged only |

Each notification on 1E4D carries the sensor's UART stream in chunks of up
to 20 bytes, not cut at frames. The WitMotion parser takes any chunk size;
a lost notification breaks one frame, which it counts as bad and resyncs.
A drop of the link (reason in the console line) reconnects after 1,000ms.
A connection parameter update the sensor asks for is accepted and logged.
The characteristics ACA3 and 6DAA are never written.

The IMU's link is one of up to 8 on the panel's BLE host: the host and the
C6 image hold 8 connections each (`CONFIG_BT_NIMBLE_MAX_CONNECTIONS`,
`CONFIG_BT_LE_MAX_CONNECTIONS`), for the IMU, the Dial, 4 sensor nodes,
the label printer and a device update. These are the hub's 8 clients, listed in
`PANEL_BLEC_CLIENTS` (`firmware/panel/main/panel_blec.h`). The IMU's tokens carry owner 0. The hub runs one scan or one connect at a time across the clients:

| The IMU asks | While another client | The hub |
| --- | --- | --- |
| a scan | connects | cancels that connect and starts the scan once its event came, at most 2,000ms later |
| a scan | scans | ends the IMU's scan at once with status 0xFFFD (busy): `THE SCAN DID NOT START: TRY AGAIN (CODE 65533)` |
| a connect | scans or connects | puts the IMU in the hub's queue, first come first, and answers it busy, or with its turn (0xFFFC) once the next turn is the IMU's; the IMU tries again after 1,000ms, or 20ms with its turn, with its error unchanged, and connects after at most one attempt of each other client |

With no other client active every action and event of the IMU passes at once.
A C6 image with 3 links refuses a fourth connect; the console line names
it (below). Such an image reports esp_hosted 2.13.0, as the release's 5-link
image does, so the C6 RADIO row on SETUP > UPDATES > SINGLE UPDATES offers
`HOLD 2s TO REINSTALL THE C6 RADIO` for it.

The connect values are chosen as a phone's central asks them, not
measured against others; they sit together in
`protocols/bleuart/include/bleuart.h` (`BLEU_ITVL_*`, `BLEU_LATENCY`,
`BLEU_SUPERVISION`, `BLEU_CONN_SCAN_*`). The connect uses the own address
type the sync inferred (`ble_hs_id_infer_auto()`). On one panel (station,
2026-11-05) the first try connected 1.09s after the tap, and the first
frames came 1.88s after it. The controller then moved the link to
interval 20ms and supervision timeout 5,120ms. The MTU came out at 64.

NO CONNECTION reads `NOT CONNECTED: SENSOR ON? CLOSE THE PHONE'S APP`:
a phone connected to the sensor keeps the panel out, because a connected
peripheral stops advertising. Any central in range can connect to the
sensor; it has no pairing.

The link is not authenticated: the sensor's ISSC service offers no
pairing or bonding. A BLE device in range that wins the connection to the
stored address and serves the ISSC service can send angle frames the panel
takes as the sensor's. RUDDER AUTO's run with ANGLE SOURCE IMU programs end
points from them. [Release signatures](ReleaseSignatures.md) lists this as a current limitation.
RUDDER's zero on the IMU therefore lasts until the restart and is never
saved; a zero on the AS5600 is.

RUDDER AUTO refuses the IMU's AXIS Z, yaw, in 6-AXIS and in 9-AXIS.
On a BWT901CL on the bench, against RUDDER AUTO's 0.5° tolerance:

| IMU algorithm | Yaw on a rudder |
| --- | --- |
| 6-AXIS | drifts 2.4° in 100s: no magnetometer holds it |
| 9-AXIS | rose 24° while the rudder moved, fell back, and settled 38° off with the servo unpowered; the servo's magnetic field near the sensor is suspected, not measured |

AXIS X (roll) and Y (pitch) hold to gravity and stay allowed in either
mode. Mount the sensor so the hinge is its X or Y axis: turned 90° from a
mount on yaw. With AXIS Z saved, the READY card's ANGLE row reads `IMU YAW DRIFTS: TURN IT, SET IMU AXIS X OR Y` in red and ARM + START is refused. A tap
on the row opens the IMU YAW list, titled `TURN THE IMU 90° SO THE HINGE
IS X OR Y`, with the two axes that work and no other: `USE IMU AXIS X
(ROLL)`, `USE IMU AXIS Y (PITCH)`. A pick writes IMU axis and saves it,
as SETUP > WIRELESS does. SETUP > WIRELESS still offers AXIS Z, which TEST
and LIMIT RUN read for their angle columns. Another IMU algorithm drops RUDDER's zero and MAX, as another
AXIS or SIGN does.

## The sensor

Frames: 0x55, the type, four int16 words little-endian, the low byte of the
sum. The panel uses 0x53 (the angles, 180° at 32768, and the firmware
version) and 0x52 (the battery, the fourth word unsigned, V x 100). It asks
the sensor for these two only (RSW, below). A 0x51 frame from a sensor at
another RSW fills the reading's temperature (°C x 100), which no screen and
no console line shows; 0x54 is not used. Only an angle frame makes the
reading valid.

| Command | Bytes | Sent |
| --- | --- | --- |
| unlock | `FF AA 69 88 B5` | before every other command; harmless on the older firmware (not measured on this sensor) |
| RSW, SAVE | `FF AA 02 0C 00`, `FF AA 00 00 00` | once on a connection whose first 8 good frames show other types than 0x52 and 0x53 |
| CALSW 1, 3s, CALSW 0, SAVE | `FF AA 01 01 00`, `FF AA 01 00 00`, `FF AA 00 00 00` | `HOLD 2s: CALIBRATE` in SETUP > WIRELESS > IMU, connected |
| RATE, SAVE | `FF AA 03 <code> 00`, `FF AA 00 00 00` | a change of IMU rate: 0x06 10Hz, 0x07 20Hz, 0x08 50Hz, 0x09 100Hz, 0x0B 200Hz |
| AXIS6, SAVE | `FF AA 24 01 00` (6-AXIS) or `FF AA 24 00 00` (9-AXIS), `FF AA 00 00 00` | a change of IMU algorithm |

Commands go on 8841, 50ms apart, one write in flight, each answered
within 1,000ms. With WRITE in 8841's properties the panel writes with a
response; with WRITE NO RESPONSE only, without. A write that is refused or
not answered drops the rest of its group and shows `THE SENSOR DID NOT TAKE THE COMMAND: TAP AGAIN`. What the group was for is due again at the next
connection: a calibration's exit (unlock, CALSW 0, SAVE), an RSW, a RATE
or an ALGORITHM, with the SETUP values of then. IMU OFF fails a write in flight
the same way, so a calibration ended by IMU OFF still sends CALSW 0 and
SAVE once the sensor is connected again. A group is sent whole on one
connection or not at all: a link that ends between two commands of a
group, in a 50ms gap, drops the rest, and the whole group, from its
unlock, is due again at the next connection. A link that ends between the
unlock and CALSW 1 of a calibration's start fails the calibration.

A calibration is DONE once its SAVE was written: with a response the sensor
has answered it, without one the C6 has sent it. After the 3s its row stays
locked until then. A link lost, a write that fails or IMU OFF before that ends
it as `CALIBRATION NOT SAVED IN THE SENSOR: CALIBRATE AGAIN`. The exit that
goes at the next connection ends the sensor's calibration mode and saves what
the sensor holds by then; it may have moved since, so calibrate again. A refused unlock or CALSW 1 at
the calibration's start fails the calibration at once, and its exit goes
as after any end. A RATE or ALGORITHM change made while the sensor is not
connected waits until its frames arrive. A change made during calibration
waits until after CALSW 0 and SAVE. Unlock, the writes and SAVE are queued
together only when all fit in the 8 command slots. Until then, the change
waits; the eventual write uses the latest SETUP value. A new RATE takes
effect after the sensor is switched off and on.

RATE goes to the sensor only when it changes, not at each connect: each
RATE comes with a SAVE to the sensor's flash, and the rate takes effect
only after a power cycle. SETUP's RATE is what the panel asks for, 50Hz
by default. The sensor runs the rate it last saved, 10Hz as shipped. The
IMU entry's Frames row and its state, SETUP > WIRELESS > IMU, show the rate the angle frames
arrive at, as measured on the panel. Which RATE values fit the BLE link
depends on the frames a sample (RSW, below).

RSW (register 0x02) sets which frames the sensor sends. As shipped it is
0x1E: 0x51, 0x52, 0x53 and 0x54, 4 frames of 11 bytes a sample. The panel
writes 0x0C: 0x52 and 0x53, 2 frames a sample. The stream is the
read-back. The panel looks at the first 8 good frames of each connection,
2 samples at 0x1E and 4 at 0x0C. Other types, or no 0x52 among them, make
RSW due: unlock, RSW 0x0C, SAVE, once on that connection, in one group
with a RATE or ALGORITHM change due at the same time. A sensor that sends
0x52 and 0x53 only gets no write, so its flash takes no SAVE for it. A
refused RSW write is due again at the next connection, as a RATE is. The
sensor stores RSW with the SAVE, so it holds across the sensor's power
cycles. Whether a new RSW takes effect at once or only after a power cycle
is not measured; until it takes effect, each connection writes it again.

The link's capacity, measured on one panel (station, 2026-11-06): the
sensor lay still within 1m, the C6 ran esp_hosted 2.13.0, MTU 64,
connection interval 16 x 1.25ms (20ms).

| Rate, RSW | Time | Frames | Bad bytes |
| --- | --- | --- | --- |
| about 144Hz, 0x1E | 50s | 28,467: 569 frames/s, about 6.3kB/s | 23,955 |
| 10Hz, 0x1E | 36min | 71,912 | 8 |

Bad bytes are bad sums plus resync bytes (`bad` in the console line). The
link carries about 570 frames/s. At 4 frames a sample that overflows above
about 140Hz. At 2 frames a sample the link has room for about 285Hz, so
200Hz fits; 200Hz at RSW 0x0C is not measured yet.

Current limitation: the sensor keeps RSW 0x0C in its flash. Another device
that reads the sensor afterwards, a phone app or a flight controller, gets
0x52 and 0x53 frames only, no acceleration (0x51) and no magnetic field
(0x54). The sensor's own app sets RSW back.

IMU OFF during a
calibration ends it FAILED; its CALSW 0 and SAVE go at the next connect.
ZERO takes the current angles as zero on the panel; nothing goes to the
sensor, and a restart forgets it. SERVO LIVE's ZERO row with ANGLE SOURCE
IMU asks the same ZERO.

## The filter

IMU filter (SETUP > WIRELESS > IMU, key `imu_filter`) is a low-pass on the
angle, on the panel. It runs once per angle frame and per axis:

```text
deg += (new - deg) / k        k = IMU filter, 1 to 50, default 1
```

| Value | Effect |
| --- | --- |
| 1 | no filtering: each frame's angle as it came |
| k | each frame moves the angle by 1/k of the rest; it covers 63% of a step in about k frames |
| 0 or above 50, stored | taken as 1 or 50 |

The time constant is about k frames, so it depends on the rate the sensor
runs, which is its saved rate and not SETUP's RATE (see above). At 10Hz,
IMU filter 10 takes about 1s to 63% of a step; at 50Hz about 0.2s.

- Every reading uses the filtered angle: the IMU entry's angle rows, ZERO, RUDDER,
  AUTO, the servo test and the LIMIT RUN.
- The first angle frame after a connect, a reconnect, a bind, IMU ON or a
  stale reading seeds the filter: the angle starts at that frame's value,
  not at 0.
- The difference is wrapped to -180 to 180° first. A crossing from 179.9°
  to -179.9° moves the angle 0.2° the short way, not through 0. This
  holds on every axis.

The still time is the sensor's and is kept per axis: an axis' angle within
0.5° (`IMU_STILL_DEG`) of the first frame of that axis' stretch. RUDDER
AUTO, the servo test and the LIMIT RUN read the still time of the IMU axis
setting, the axis they take the angle of. The other two axes may move: a
pitch that creeps 1°/s does not hold a still yaw's still time at 0. While
an axis' filtered angle lags the sensor's by more than 0.05°
(`IMU_SETTLE_DEG`), that axis' still time reads 0. The panel works out
that lag per axis from the distance at the stretch's first frame, shrunk
by (1 - 1/k) each frame. Once it is 0.05° or less, the still time counts
from the sensor's stop. On every frame after that the still time also
reads 0 while the filtered angle lies more than 0.05° from the frame's, so
a drift inside the 0.5° holds it at 0 until the filter catches up. RUDDER
AUTO, which waits for 500ms of still time, then takes a settled angle,
within 0.05° of the sensor's. AUTO waits up to 3,000ms after the last pulse of a
move's ramp ([Servo](Servo.md#the-ramp-of-a-runs-moves)) plus the filter's longest settle (`imu_filter_settle_ms()`): the frames a
distance of 180° needs to come within 0.05°, at 1.5 times the frame period
measured, 300ms a frame at most. That is 0ms for IMU filter 1, 11,700ms
for IMU filter 10 at 10Hz and 60,900ms for IMU filter 50 at 10Hz. On
the IMU the wait also holds 10,000ms for the sensor's creep and IMU
settling time (below). The report names the wait: `within 27700ms after
the move` for IMU filter 10 at 10Hz and the default settling time.

## The settle rule

The still time alone does not hold a sensor that creeps after a step.
The BWT901CL in 6-AXIS keeps moving toward its final value for 5s to 8s
after a servo step, the remaining error x0.55 a second (a time constant
of about 1.7s; bench of 2026-11-17, IMU filter 1, 100Hz, 5.00V and
6.00V). Over 500ms that creep stays inside 0.5°, so the still time
passes 0.6s to 2.3s after the surface arrives, 0.8° to 0.9° from where
the reading settles (RUDDR044). Its tail is slower still: under a 2.0s
window within 0.20°, measures taken 4.1s to 6.2s after the surface
arrived lay 0.14° to 0.26° from the value held 10s later, the reading
moving 0.07°/s to 0.1°/s (bench of 2026-11-18), a second component with
a time constant of about 3.5s.

RUDDER AUTO on the IMU therefore also waits until the angle held within
IMU precision over the last IMU settling time
(`shared/servo/servo_settle.c`). The readings since the command are kept
in 100ms buckets of their lowest and highest angle; the angle is taken
once the buckets reaching back IMU settling time from the newest reading
span IMU precision or less.

| Setting | Key | Range | Step | Default |
| --- | --- | --- | --- | --- |
| IMU settling time | `imu_settle_s` | 0.5 to 10.0s | 0.5s | 3.0s |
| IMU precision | `imu_prec` | 0.05 to 1.00° | 0.05° | 0.10° |

A reading that comes to its final value as e x exp(-t / tau) moves
e x (exp(W / tau) - 1) over a window W. A window W within P leaves at most
P / (exp(W / tau) - 1) to go: 0.03° with the defaults at tau 1.7s, 0.08°
at tau 3.5s. Both settings are read when the run starts. The servo test
and the LIMIT RUN do not use them: the servo test times a move by the
still time and decides nothing by the angle, and the LIMIT RUN reports the
angle at the furthest free position without a still test. The rule's
effect on a run is in [Servo: AUTO end points](Servo.md#auto-end-points).

Current limitation: with IMU filter above 1, a move of the servo test
counts as late when the filtered angle has not settled by the next
command. A move that settles in time is timed to the sensor's stop.

The model in `shared/bench/imu.c` also takes another sensor's angles:
`imu_feed_angles(m, roll, pitch, yaw, now_ms)`, one call per frame, in
degrees and in ms of the 32-bit clock. Those angles take the same filter,
still time, rate and stale time as a WitMotion angle frame; the same
angles at the same times give the same reading on both paths
(`test_imu_angles`). The angles keep their float resolution, not the
WitMotion's 180° / 32768 (0.0055°) a step. An angle below -180° or at 180°
and above is wrapped to -180 to 180° first. A frame with an angle that is
not finite is dropped whole, and the reading goes stale 300ms after the
last finite frame. A frame fed this way counts in the rate and leaves the
frame count, the version, the battery and the temperature as they are. The
panel feeds the angle node's roll and pitch this way
(`shared/ui/wireless/ang_node.c`); the BWT901CL's frames go through `imu_feed()`.

## Console lines

The lines carry the tags `imu` and `ble`:

```text
I (…) imu: IMU ON: starting Bluetooth LE
I (…) ble: synced in <n>ms, own address type <t>
I (…) ble: scan for 10000ms
I (…) ble: connect to 00:0C:BF:08:19:29 type 0 for 5000ms
I (…) ble: connect: own address type 0, interval 24-40 x 1.25ms, latency 0, timeout 400 x 10ms, scan 96/48 x 0.625ms
I (…) ble: connect: last report <r>dBm, <a>ms ago
I (…) ble: connect: status 0x0, handle <h>, token <k>
I (…) ble: connect: record: handle <h>, peer 00:0C:BF:08:19:29 type 0 (over the air type 0), own type 0, role 0, interval <i> x 1.25ms, latency 0, timeout <s> x 10ms, clock accuracy <c>
I (…) ble: MTU exchange: status 0, MTU <m>
I (…) ble: 6DAA: 8 bytes 00 0C 00 0C 00 00 00 02
I (…) imu: link <a> -> <b>, error <e> code 0x<c>
I (…) imu: <n> frames in 1000ms, rate <r>Hz, roll <x> pitch <y> yaw <z> deg, bad <k>, battery <v>V, <d> events dropped
I (…) imu: command FF AA 69 88 B5
I (…) ble: disconnect: reason 0x<r>, handle <h>, token <k>
I (…) ble: disconnect: record: handle <h>, peer …
I (…) ble: connect: failed to be established, reason 0x<r>
W (…) ble: connect refused by the C6 radio, HCI 0x<c>: it holds no further link; a C6 image with 3 links takes no fourth: install the release's C6 image with the C6 RADIO hold in SETUP > UPDATES
```

The last line comes for HCI 0x09 (connection limit exceeded) and 0x07
(memory capacity exceeded). Which of the two the C6's controller gives is
not measured. Reason 0x23E is HCI 0x3E, connection failed to be established, as NimBLE
reports it (0x200 + the HCI code). The console build's `ble controller`
sends the C6's controller init and enable requests again
([BenchConsole.md](BenchConsole.md)).

`<n> frames` counts frames of every type; the rate counts angle frames.

## Limits

| Item | Value |
| --- | --- |
| battery | 250mAh, 4h on a charge (datasheet) |
| output rate | 0.2 to 200Hz, 10Hz as shipped; the panel offers 10 to 200Hz, 50Hz by default |
| BLE throughput | about 570 frames/s, about 6.3kB/s, on one panel (station, 2026-11-06, MTU 64, interval 20ms); 4 frames a sample overflow it above about 140Hz, 2 frames a sample (RSW 0x0C) leave room for about 285Hz; 200Hz at RSW 0x0C is not measured |
| connect | on one panel (station, 2026-11-05) these values connected on the first try; with interval 15ms, supervision timeout 1,000ms and a 10ms/10ms connect scan, 35 tries at -59dBm ended with HCI 0x3E |
| accuracy X, Y | 0.05° (datasheet), 0.2° (maker's web page) |
| accuracy Z | 1° after the magnetometer's calibration, which the servo's motor disturbs; Z drift without it is not stated |
| a run's angle | the automatic test judges in AS5600 counts: 360 / 4096 = 0.088° a count; RUDDER, AUTO, the LIMIT RUN and MEASURED take the degrees as read, shown to 0.01° |
| a link drop | whether the sensor's module buffers or discards the bytes it cannot send is not known; the panel reconnects after 1,000ms while IMU is ON |
| Wi-Fi beside BLE | the C6 time-shares its radio; the effect on either is not measured |
| links on the host | 8 (IMU, Dial, 4 sensor nodes, label printer, device update); a C6 image built before `CONFIG_BT_LE_MAX_CONNECTIONS=8` holds 6, one before `=6` holds 5, one before `=5` holds 3; the IMU beside other links is not measured |
| writes | whether a write on 8841 reaches the sensor is not measured |
| the reading's age | stale after 300ms |
