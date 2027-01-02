# rcnode

This module is the Bluetooth LE (Low Energy) protocol of the rcbench sensor
nodes: the power node, an ESP32-C6 that reads an INA228 on the ESC's
(electronic speed controller's) XT60 power path, and the balance node, an
ESP32-C6 with a vibration sensor and an index sensor, and the angle node, a
Waveshare ESP32-S3-Touch-LCD-1.69 or -1.85 that reads a control surface's deflection
from its accelerometer, and the servo node, an ES3C28P
beside its own IOmcu. A node sends finished readings. The node firmware
(`firmware/node`) encodes the packets, the panel decodes them, and the host
suite holds both to one layout.

| Part | Files | Depends on |
|---|---|---|
| Core | `rcnode.c`, `rcnode_win.c`, `rcnode_adv.c`, `rcnode_cfg.c`, `rcnode_ang.c`, `rcnode_srv.c`, `rcnode_tun.c`, `rcnode_sub.c`, `rcnode_int.h`, `include/rcnode.h`, `include/rcnode_tun.h`, `include/rcnode_sub.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. A node is a GATT (generic attribute profile)
server on its own Bluetooth stack. The caller moves the bytes.

## Constraints

- Every packet is little-endian and starts with a 6-byte header: `type`
  (1 byte), `seq` (1 byte, counts the packets of one characteristic, wraps
  at 256) and `t_node` (4 bytes, the node's clock in µs, wraps at 2^32µs,
  71.6min).
- `rcnode_t_diff()` gives the signed time between two `t_node` values
  across the wrap. It is correct while the two lie less than 2^31µs
  (35.8min) apart. `rcnode_seq_lost()` gives the packets lost between two
  `seq` values: 0 to 255.
- A packet's length is fixed by its type. The decoder refuses another
  length, an unknown type and a field outside its range. It keeps flag bits
  that are not defined; STATUS has none, its byte 7 is the firmware's rc.
- All packets are 20 bytes or fewer, which fits the default ATT (attribute
  protocol) MTU (maximum transmission unit) of 23, except the balance
  report: 24 bytes, which needs an MTU of 27 or more, the servo frame: 26
  bytes, which needs 29 or more, and CONFIG: 30 bytes, 32 with LENGTH
  (`RCNODE_PKT_MAX`), which needs 33 or 35 or more. The servo role's
  channel packets are longer: `RCNODE_T_SRV_PASS` 62 bytes (MTU 65),
  `RCNODE_T_SRV_WIN` 124 bytes (MTU 127) and the tunnel's answer
  `RCNODE_T_SRV_TANS`, 9 + 13n bytes, 243 at most (`RCNODE_PKT_LONG`, MTU
  246) and the subscribed page `RCNODE_T_SRV_PAGE`, 14 + 2n bytes, 78 at
  most (MTU 81). These two are the packets whose length is not fixed by
  their type: byte 7 of `RCNODE_T_SRV_TANS` and byte 10 of
  `RCNODE_T_SRV_PAGE` give n, and `rcnode_len()` returns 0 for both. The node and
  the panel ask for an MTU of 247. The panel's host cuts a notification
  into events of 40 bytes, each with its offset and the notification's
  number; every packet of `RCNODE_PKT_MAX` or less is one event, a longer
  one is joined again from one notification's events
  (`shared/node_link/include/srv_win.h`). The joiner takes
  `RCNODE_T_SRV_PAGE` as well, up to 78 bytes.
- The service and characteristic UUIDs (universally unique identifiers)
  share the base `72636265-6E63-6800-XXXX-000000000000`. The first 7 bytes
  spell "rcbench" in ASCII.

| XXXX | Characteristic | Properties | Content |
|---|---|---|---|
| 0100 | the node service | | |
| 0101 | STREAM | NOTIFY | power: windows, accumulators, run extremes; balance: reports; angle: frames; servo: the servo frame; every role: `RCNODE_T_STATUS` |
| 0102 | STATUS | READ, NOTIFY | `RCNODE_T_STATUS`, notified every 1000ms |
| 0103 | CONTROL | WRITE, WRITE WITHOUT RESPONSE | 1 to 19 bytes (`RCNODE_CTL_MAX`), below |
| 0104 | INFO | READ | `RCNODE_T_INFO` |

### Packets

| Type | Name | Characteristic | Length | Rate |
|---|---|---|---|---|
| 0x01 | `RCNODE_T_PWR_WIN` | STREAM | 20 bytes | every 20ms |
| 0x02 | `RCNODE_T_PWR_ACC` | STREAM | 20 bytes | every 500ms |
| 0x03 | `RCNODE_T_PWR_RUN` | STREAM | 18 bytes | every 500ms |
| 0x04 | `RCNODE_T_PWR_FRONT` | STREAM | 10 bytes | after FRONT on the link, at once and after each change |
| 0x20 | `RCNODE_T_BAL_REPORT` | STREAM | 24 bytes | every 250ms |
| 0x30 | `RCNODE_T_STATUS` | STATUS, STREAM | 20 bytes | every 1000ms and on a read |
| 0x31 | `RCNODE_T_INFO` | INFO | 20 bytes | on a read |
| 0x32 | `RCNODE_T_CONFIG` | STREAM | 30 bytes; 32 bytes with LENGTH | after CONFIG on the link, at once and after each change |
| 0x40 | `RCNODE_T_ANG` | STREAM | 20 bytes | every 20ms |
| 0x41 | `RCNODE_T_ANG_SET` | STREAM | 32 bytes | after AXIS, ARC, OWNLEN or CAL on the link, at once, after each change and every 200ms while a face is gathered |
| 0x50 | `RCNODE_T_SRV` | STREAM | 26 bytes | every 100ms |
| 0x51 | `RCNODE_T_SRV_PW` | STREAM | 24 bytes | every 100ms after SRV_PWREP on the link |
| 0x52 | `RCNODE_T_SRV_WIN` | STREAM | 124 bytes | every 50ms or 100ms after SRV_WINREP on the link |
| 0x53 | `RCNODE_T_SRV_PASS` | STREAM | 62 bytes | every 500ms after SRV_WINREP, while the IOmcu serves PASS_STAT |
| 0x54 | `RCNODE_T_SRV_TANS` | STREAM | 9 + 13n bytes, 243 at most | once per SRV_TUN |
| 0x55 | `RCNODE_T_SRV_PAGE` | STREAM | 14 + 2n bytes, 78 at most | once a period of each SRV_SUB slot |
| 0x56 | `RCNODE_T_SRV_LIM` | STREAM | 30 bytes | every 500ms after SRV_TRIP on the link, and once after each SRV_TRIP write: flags, the rail's current limit (POWER `RAIL_MA`), the critical trips (POWER `TRIPPED` bits 0 to 9) and the 9 ports' critical limits (POWER `CRIT_MA`), board 4 from protocol 4.49 |

The byte tables of each packet are in `include/rcnode.h`, beside its
struct.

The STATUS packet goes on STREAM as well, so a central that subscribes to
STREAM alone, as protocols/bleuart's does, receives it. The panel reads
STATUS from STREAM; the STATUS characteristic stays, read and notified,
for a phone's BLE scanner. Its `seq` counts
STATUS packets; a gap in STREAM's own `seq` is counted over the other
types only.

- **Power window.** Flags, the sample count, the mean and the highest
  current (µA, signed 32 bits), the mean and the lowest bus voltage (2mV
  steps, 16 bits, 0 to 131.07V). A current sample at either end of the
  INA228's 20-bit range is a clip: it is counted and flagged, and it is not
  part of the mean or the highest value. A window without a current value
  carries the highest current `RCNODE_I_NONE` (INT32_MIN). A window without a
  sample carries the lowest voltage `RCNODE_V_NONE` (65535). The flag
  `RCNODE_WF_PACK` is set when the mean voltage is 5.0V or more.
  `RCNODE_WF_NO_ADDR` (0x40), without `RCNODE_WF_ONLINE`, says that the node
  cannot read its INA228 address setting; a central built before it takes the
  window as one without a reading.
- **Accumulators.** CHARGE (40 bits, two's complement) and ENERGY (40 bits,
  unsigned) exactly as the INA228 holds them, the die temperature in 0.01°C
  steps, and `epoch`. The node never clears the accumulators. The part
  clears them at its own reset and at each set-up the node writes, and
  `epoch` counts those set-ups (wraps at 256). The panel takes the
  difference from the first packet of a run with `rcnode_charge_delta()`
  and `rcnode_energy_delta()`, both across the 40-bit wrap, and converts
  the steps with the calibration INFO names. Before each difference it asks
  `rcnode_acc_restarted()`: a change of epoch, or a fall in ENERGY under the
  same epoch, is a restart, and the newer packet becomes the new start. A
  part reset the node has not caught yet reads 0 under the old epoch;
  taken as a difference, ENERGY from 1,000,000 to 0 would be 2^40 - 10^6
  steps, about 22GJ. ENERGY only rises while the part counts, and 2^40
  steps of 20mJ are no wrap a bench reaches. CHARGE is not used for the
  rule: it falls whenever the current flows back into the pack.
- **Run extremes.** The tag of the last RUN write, the highest current and
  the lowest voltage of every window since, and the number of windows. A
  radio gap loses no peak. Tag 0 is the tag before any RUN write.
- **Balance report.** What shared/vibe's demodulator reports for one
  window (`vibe_report_t`): 16 bits of flags, quality (%, 0 to 100),
  revolutions counted (saturating at 255), rpm (1rpm steps), the period
  spread (0.1% steps), the 1x, 2x and blade-pass magnitudes (mg, or ADC
  counts with `RCNODE_BF_COUNTS`), the 1x phase (0.1° steps from the index
  edge, counted in the order points pass the index sensor, which is
  against the direction of rotation, as shared/vibe counts it; 0 to 3599),
  and the broadband rms
  (root mean square) in mg. Flag bits 0 to 12 are vibe's `VIBE_F_*` bit for
  bit, `VIBE_F_RESTARTED` (0x0800) and `VIBE_F_AMBIG` (0x1000) included;
  bit 15 is `RCNODE_BF_COUNTS`.
  The 2x and blade-pass phases stay out (they would take the packet to 28
  bytes, and the balance methods use the 1x phase alone), and the sensor's
  DC level travels as `RCNODE_BF_DC_OK` only. The encoder writes the phase
  modulo 3600 and refuses a quality over 100; the decoder refuses a phase
  of 3600 or more and a quality over 100. The balance node
  (`firmware/node/main/sensor/node_bal.c`) sends it.
- **Status.** Flags in byte 6 (battery low under 3.5V, no battery, battery
  read failed, sensor online, pack present, held awake by the console, STREAM
  subscribed, unbind), the rc of the firmware version in byte 7, the cell
  voltage in mV, MAJOR, MINOR and PATCH of the firmware version in bytes 10
  to 12, the sensor's state
  (`rcnode_sensor_t`), and three 16-bit counters that wrap: failed bus
  transactions, sensor set-ups after a reset or a loss, and STREAM packets
  not sent.
  The rc (`fw_rc`) is N of `MAJOR.MINOR.PATCH-rcN`, 1 to 255. 0 is a final
  release, or a node built before the field, which sends 0 there. A central
  built before the field reads bytes 6 and 7 as one 16-bit flags field and
  tests single bits of 0 to 7, so the rc changes nothing for it. Bits 8 to
  15 of that field are taken: a new flag needs another place.
- **Info.** The protocol version (1), the role (1 power, 2 balance, 3
  servo, 4 angle), the board (1 = Waveshare ESP32-C6-Zero, 2 = the LCDWIKI
  ES3C28P 2.8" ESP32-S3 display board, 3 = the Waveshare
  ESP32-S3-Touch-LCD-1.85, 360 x 360 round, 4 = reserved for
  nodes on the discontinued Waveshare ESP32-C6-Touch-LCD-1.47, 5 = the
  Waveshare ESP32-S3-Touch-LCD-1.69, 240 x 280),
  the address and its type, and for the power node the INA228's address
  the node found it at (0x40 to 0x4F; 0 before a find or after a search
  that found none), ADCRANGE and the shunt in force in µΩ. ADCRANGE is
  `rcnode_adcrange()` of the shunt: 1 (±40.96mV) while 40.96mV over the
  shunt reaches 500A (`RCNODE_FS_WANT_MA`), that is 50 to 81µΩ; 0
  (±163.84mV) from 82µΩ up. `rcnode_fs_ma()` is the full scale of a range
  over a shunt: 1,310,720mA at ADCRANGE 0 on 125µΩ, 327,680mA at ADCRANGE
  1. The windows carry µA the node scaled already; the central converts
  CHARGE and ENERGY and sets the clip bound with INFO's range and shunt. A
  node built before the rule sends 1 for every shunt and a central built
  before it takes 0 and 1 alike, so either mix reads the right current up
  to the full scale INFO names.
- **Config.** The node's own settings: flags (`RCNODE_CF_SHUNT`: the role
  keeps a shunt and an address; `RCNODE_CF_RANGE`: the node keeps a range
  choice, `RCNODE_RANGE_*` in bits 2-3, `rcnode_cfg_range()`; bits 4-7:
  the update kind of the image the node runs, `BLEOTA_KIND_*` 1 to 15,
  `rcnode_cfg_kind()`, 0 from a node built before), the INA228
  address setting
  (`RCNODE_I228_AUTO` 0, or 0x40 to 0x4F), the shunt in force and the
  shunt both ends last agreed on (µΩ), the seconds since the node's own
  change of the shunt (`RCNODE_AGE_NONE` 0xFFFF for none since its start),
  and the name in 16 bytes, NUL padded ("" for none). The decoder refuses
  a name `rcnode_uname_ok()` does not take, padding that is not NUL and an
  address setting out of range; the panel holds a shunt it takes to 50 to
  10,000µΩ. Its `seq` is CONFIG's own count, as STATUS's is, so a gap in
  STREAM's `seq` stays a lost packet. A node sends it only after a central
  wrote CONFIG on the link, so a central built before it never receives
  one; INFO keeps its 20 bytes. LENGTH: once the central wrote LENGTH on
  the link, an angle node sends the 32-byte form, `RCNODE_CONFIG_LEN2`,
  with its own LENGTH setting in bytes 30-31 (mm, 0 for none); the
  decoder takes 30 or 32 bytes and sets `has_len` for 32. A central built
  before LENGTH never writes it and so never receives the 32 bytes its
  length check refuses; a node built before LENGTH refuses the write by its
  operation (ATT error 0x13) and keeps its 30 bytes. The 32-byte form needs
  an ATT MTU of 35 or more.

- **Board values.** What the power node's INA228 board does between the
  pack and the part: flags (`RCNODE_FF_REVERSED`: the board measures a
  discharge as a negative current), a byte of 0 and the voltage factor
  (uint16, 0.001 a step, 1000 to 10000; 0, `RCNODE_FACTOR_NONE`, when the
  node cannot read its own). A node sends it only after a central wrote
  FRONT on the link, so a central built before it never receives one. Its
  `seq` is its own count, as CONFIG's. Windows, accumulators and run
  extremes carry values the node has corrected: the central applies
  neither the factor nor the sign.

- **Angle frame.** One frame of the angle node every 20ms: the angles
  of gravity about the board's X and Y axes (int16, 0.01° steps, -18000
  to 17999, that is -180.00° to 179.99°, positive a right-hand turn about
  the axis), the two qualities qx and qy (uint16, 0.0001g steps: gravity
  in the plane each angle is read in, 1g with the axis level), flags
  (`RCNODE_ANF_NO_YAW` always, `_UNCAL` without a calibration, `_STEEP_X`
  and `_STEEP_Y` for a quality under 0.50g, `_CLIP` for a sample at the
  accelerometer's full scale, `_ZEROED` while the node's screen shows its
  own zero, `_WARMING` (0x0040) while the node warms up after power-up and
  refuses ZERO, `_ZERO_REFUSED` (0x0080) from a panel ZERO the node took
  and refused until it takes one, clear at each new link), the samples in the frame (1 to 32, `RCNODE_ANG_N_MAX`),
  the die temperature (int8, °C), the temperature's rate (int8, 0.1°C/min
  steps, byte 18; 0 without a rate) and 1 byte 0. `t_node` is the frame's last
  sample. The angles are calibrated and never zeroed: a ZERO changes the
  node's screen only. The node's maths (shared/bench/include/hinge.h) writes the
  steps with `hinge_cdeg()` and `hinge_q_steps()`; the panel reads them
  with `rcnode_ang_deg()` and `rcnode_ang_g()`. The encoder and the
  decoder refuse an angle out of range and a sample count of 0 or over 32;
  the decoder ignores byte 19 and keeps flag bits that are not defined.
  `_WARMING` and the rate are additive: a node built before them sends 0
  in byte 18 and no flag, a central built before them ignores both.

- **Angle settings.** `RCNODE_T_ANG_SET` (0x41), 32 bytes, needs an ATT
  MTU of 35 or more. The angle node sends it only after a central wrote
  AXIS, ARC, OWNLEN or CAL on the link: at once, after each change of a
  field other than `held_ms` and `spread_mg`, and every 200ms
  (`RCNODE_ANG_SET_MS`) while a face is gathered, until the link ends.
  A central that never writes these operations never receives one.

  | Byte | Field | Value |
  | --- | --- | --- |
  | 0 | type | 0x41 |
  | 1 | seq | STREAM's sequence number |
  | 2-5 | t_node | the packet's time, µs, uint32 |
  | 6 | axis | NODE AXIS: 0 X, 1 Y |
  | 7 | arc_deg | ARC SCALE in °: 10, 20, 30, 45, 60 or 90 |
  | 8-9 | len_mm | the node's own LENGTH in mm, uint16: 0 or 10 to 500 |
  | 10 | state | 0 IDLE (no session), 1 READY, 2 GATHER (a face is gathered), 3 TAKEN (the face in byte 11 is taken), 4 SOLVED (accepted, in force), 5 REFUSED (the solve was refused) |
  | 11 | face | the face being gathered or the last one begun, 0 to 5; 0xFF none |
  | 12 | have | bit k set: face k taken in this session |
  | 13 | why | 0 none, 1 MOVED (the face began again: its 40ms means spread 8mg or more, why_mg), 2 NO SAMPLES (no sample for 100ms: begun again), 3 WARMING (FACE refused, or the face began again: the node warms up), 4 BUSY (START refused: the node's screen or console runs CALIBRATE), 5 NO SESSION (FACE or SOLVE without START), 6 NO SENSOR (FACE refused: the accelerometer is not online) |
  | 14-15 | held_ms | how long the face under way has held still, 0 to 2000ms |
  | 16-17 | spread_mg | the spread of its 40ms means so far, mg |
  | 18-19 | why_mg | the spread that began the face again, mg |
  | 20 | result | the last solve's `acc_cal_err_t`: 0 accepted |
  | 21 | bad | the face (0 to 5) or the axis at fault in a refused solve, the first face missing for result 1; 0xFF none |
  | 22 | flags | 0x01 SAVED (the accepted solve is kept in NVS), 0x02 CAL (a calibration is in force), 0x04 SESSION (a remote session runs), 0x08 WARMING |
  | 23 | 0 | ignored by the decoder |
  | 24-29 | dg[6] | face k's \|g\| less 1000mg, int8, held to -127 to 127: as taken (uncalibrated) during the session, calibrated after an accepted solve; -128 (0x80) for a face not taken |
  | 30-31 | 0 | ignored by the decoder |

  Faces, the operation's byte 2 and the index of dg, name the node frame's
  axis that points up: 0 +X up (USB-C down), 1 -X up (USB-C up), 2 +Y up,
  3 -Y up, 4 +Z up (screen down), 5 -Z up (screen up). The encoder and the
  decoder refuse an axis over 1, an ARC SCALE outside the 6 values, a
  LENGTH `rcnode_len_ok()` refuses, a state over 5, a face over 5 but
  0xFF, and held_ms over 2000.

- **Servo frame.** The servo node's state every 100ms
  (`RCNODE_SRV_MS`): the node's view of the panel (`RCNODE_SRV_STANDALONE`
  0, `_LINKED` 1, `_LOST` 2, `_STOPPED` 3), the switch to ARMED
  (`RCNODE_SRV_SAFE` 0, `_ARM_WAIT` 1, `_ARM_WRITE` 2, `_ARMED` 3,
  `_ARM_ASK` 4 SAFE with the ARM card open), 16
  bits of flags (`RCNODE_SF_BEAT` the heartbeat wire edges, `_IOMCU` the
  IOmcu's IDENTITY taken, `_IOMCU_LOST` no answer for 1000ms, `_RAIL_BUSY`
  the node's screen switches the rail on, `_KA_STOP` the last KEEPALIVE
  carried STOP, `_RAIL` POWER's RAIL reads 1, `_ACCEPTED` the link took
  an ARM held on the node, `_ACCEPT_ASK` (0x0080) the ACCEPT card waits,
  `_THR_AGED` (0x0100) a THROTTLE aged out and its zero is latched,
  `_BONDED` (0x0200) the node counts this link as bonded, `_APP_MODE`
  (0x0400) the node's APP MODE is on, `_HB_KNOWN` (0x0800) the IOmcu's
  STATUS is read and the IOmcu answers, `_HB_SEEN` (0x1000) with it:
  STATUS FAULTS bit 4 is clear, the IOmcu sees the heartbeat alive; KNOWN
  alone reads NOT SEEN, both clear unknown, and an older node sends both
  clear, `_RUN_FREE` (0x2000) the node takes SRV_GRANT on this link; bits 14
  and 15, `RCNODE_SF_OFFS_MASK` (0xC000), count modulo 4 the OFFs of the rail
  or a port pressed on the node's own screen: a reader starts with the first
  frame of a link and adds the difference of two frames, and an older node
  sends 0), the IOmcu's board (3 or 4,
  0 before IDENTITY) and protocol minor, its STATUS FAULTS, POWER's
  TRIPPED, FITTED and PORT_ON (bit k port k, 0 to 8; bit 14 of these two
  bytes, `RCNODE_SRV_PORT_SUP_OFF` (0x4000), is board 3's PD mini read as
  off: clear while it is on, may be on, does not answer or is not read, with
  board 4, which has none, and from an older node; bit 15,
  `RCNODE_SRV_PORT_UNREAD` (0x8000), is set until STATUS and POWER were each
  read since the IOmcu's last IDENTITY and while the IOmcu is lost: their
  fields read 0 then without being off, and an older node never sets it; the
  encoder sends the other bits as 0 and the decoder drops them), the rail and the input in mV
  (board 4: POWER RAIL_V_MV and VIN_MV; board 3: SUPPLY V_MV and VIN_MV,
  the PD mini that feeds its rail; 0 unread), the events since the last
  frame (`RCNODE_SEV_*`: STOP taken, KEEPALIVE lost, link lost, IOmcu
  lost, ARM failed, ARMED, `_ASK_END` the ARM card closed without its
  hold, `_STALL` a stall stop taken) and `arm_why`, byte 25
  (`RCNODE_ARMWHY_*`: 1 no panel, 2 STOP, 3 no IOmcu, 4 roles, 5 all-off
  owed, 6 busy, 7 the switch waited 300ms, 8 the IOmcu refused the arming
  frame, 9 a run without its SRV_GRANT; 0 none). The node sets it where it raises ARM failed and keeps it
  until its next ARM attempt or its restart; a node of an earlier release
  sends 0. The encoder and the decoder refuse a panel field past 3 and an
  arm field past 4; the decoder takes `arm_why` as it is.

- **Servo rail packet.** `RCNODE_T_SRV_PW` (0x51), 24 bytes, needs an ATT
  MTU of 27 or more; the node sends it beside each servo frame once the
  central wrote SRV_PWREP on the link: the count of ON ends and refused
  OFFs (`seq_end`), the last one's result (`RCNODE_SPW_*`, 0 to 7), the
  node's reason to refuse (`RCNODE_SPY_*`, 0 to 7), the IOmcu's NACK code
  and the target, POWER's PORT_WANT and BEC, the rail's set point in mV
  (board 4 RAIL_MV from protocol 4.44, board 3 SUPPLY SET_MV, 0 unread),
  board 4's STATE (0 to 10; 0xFF `RCNODE_SPS_NONE` on board 3, on board 4
  before 4.44 and before IDENTITY), REASON and
  CHECK, and the longest KEEPALIVE gap of the last full second in ms. The
  encoder and the decoder refuse a result past 7, a why past 7 and a
  state past 10 but 0xFF.

- **Servo channel stream.** `RCNODE_T_SRV_WIN` (0x52), 124 bytes, every
  50ms (SRV_WINREP 1) or 100ms (2) once the central wrote SRV_WINREP on the
  link: the packet's number on the link (`num`, a missing number is a lost
  packet), the IOmcu's sense window, the active channels, the arm state,
  flags (a window closed, the same window again, PASS served, PASS FLAGS,
  the IOmcu taken), the echo of the last SRV_KAT's clock and its age at
  the node, PASS LOST and GLITCH, the channels with current and voltage
  samples, 2 bits of PASS SOURCE a channel, the channels whose window
  holds a current sample at an end of the meter's range (bits 18 to 26 of
  the source word; a node built before them sends 0, and a central built
  before them refuses a packet that sets one), the last channel write's end
  (`op_seq`, `op`, `RCNODE_SOR_*`, `RCNODE_SOY_*` or the IOmcu's NACK
  code), then 9 channels of 10 bytes: mean and highest mA (signed), mean
  mV, OUT µs and IN µs. `RCNODE_T_SRV_PASS` (0x53), 62 bytes, every
  500ms: PASS_STAT GLITCHES, then 9 inputs of PERIOD µs, MISSED and
  FRAMES. The encoder and the decoder refuse a state past 4, a mask bit
  past channel 8 (also a clip bit), a source past BENCH (2) and a result
  past 3. The rules for the channel writes are
  `firmware/node/main/servo_ble/node_srv_win.h`.

### Control

| Byte 0 | Operation | Bytes | Value | Roles |
|---|---|---|---|---|
| 0x01 | RUN | 2 | a tag, 1 to 255; the run extremes restart | both |
| 0x02 | SLEEP | 1 | | both |
| 0x03 | OFF | 1 | | both |
| 0x04 | BLADES | 2 | 1 to 12, shared/vibe's `VIBE_BLADES_MAX` | balance |
| 0x05 | RPM | 3 | 16 bits, 0 to 60000; 0 is the index mode | balance |
| 0x06 | LANG | 2 | 0 English, 1 German: the language of a display node's texts | power |
| 0x07 | SHUNT | 3 | 16 bits, 50 to 10000: the INA228 board's shunt in µΩ (`RCNODE_SHUNT_MIN_UOHM`, `RCNODE_SHUNT_MAX_UOHM`); also the agreed shunt | power |
| 0x08 | CONFIG | 1 | | both |
| 0x09 | NAME | 17 | 16 bytes, NUL padded: 0 to 16 characters A to Z, 0 to 9, space, `-`, `_`, `.`, no space at either end (`RCNODE_UNAME_MAX`, `rcnode_uname_ok()`); "" clears it | both |
| 0x0A | I228 | 2 | `RCNODE_I228_AUTO` (0), or a fixed address 0x40 to 0x4F | power |
| 0x0B | RANGE | 2 | `RCNODE_RANGE_AUTO` (0), `_FINE` (1, ADCRANGE 1), `_COARSE` (2, ADCRANGE 0 from 82µΩ) | power |
| 0x0C | ROLE | 2 | `RCNODE_ROLE_POWER` (1), `RCNODE_ROLE_BALANCE` (2) or `RCNODE_ROLE_ANGLE` (4): the role the node keeps and restarts in | power, balance, angle |
| 0x0D | ZERO | 1 | | angle |
| 0x0E | LENGTH | 3 | 16 bits, 0 or 10 to 500: the control surface's length from the hinge line to the trailing edge in mm (`RCNODE_LEN_MIN_MM`, `RCNODE_LEN_MAX_MM`, `rcnode_len_ok()`); 0 is none | angle |
| 0x0F | AXIS | 2 | 0 X, 1 Y: NODE AXIS, kept in NVS | angle |
| 0x10 | ARC | 2 | 10, 20, 30, 45, 60 or 90 (`rcnode_arc_ok()`): ARC SCALE in °, kept | angle |
| 0x11 | OWNLEN | 3 | 16 bits, 0 or 10 to 500: the node's own LENGTH in mm, kept; the LENGTH a linked panel writes (0x0E) still takes its place while the link stands | angle |
| 0x12 | CAL | 3 | byte 1 the command: 0 STATUS (a settings packet at once, nothing changes), 1 START (a new session: every face forgotten), 2 FACE (gather the face in byte 2, 0 to 5), 3 SOLVE (solve the 6 faces; kept in NVS when accepted), 4 CANCEL (end the session; the calibration before stays); byte 2 the face for FACE, 0 for the others | angle |
| 0x13 | SRV_KA | 2 | flags: `RCNODE_KA_STOP` (0x01), the panel stands stopped; every other bit refused | servo |
| 0x14 | SRV_STOP | 1 | | servo |
| 0x15 | SRV_ARM | 3 | 16 bits, not 0: the IOmcu's ARM value | servo |
| 0x16 | SRV_SAFE | 1 | | servo |
| 0x17 | SRV_PWREP | 1 | | servo |
| 0x18 | SRV_POWER | 4 | byte 1: 1 ON or 0 OFF; bytes 2 and 3, 16 bits: `RCNODE_SPT_RAIL` (0x8000) or exactly one bit of `RCNODE_SPT_PORTS` (0x01FF, bit k port k); every other value refused | servo |
| 0x19 | SRV_WINREP | 2 | the stream's period in steps of 50ms: 0 stops, 1 or 2 | servo |
| 0x1A | SRV_KAT | 4 | byte 1: `RCNODE_KA_*` as SRV_KA; bytes 2 and 3: the central's clock, ms, low 16 bits | servo |
| 0x1B | SRV_SETMV | 4 | byte 1: `RCNODE_SMV_HOLD` (0x01) or 0; bytes 2 and 3: 800 to 8400mV | servo |
| 0x1C | SRV_SOURCE | 4 | byte 1: OFF 0, PASS-THROUGH 1, BENCH 2; bytes 2 and 3: the channels, 0x0001 to 0x01FF | servo |
| 0x1D | SRV_PEAKS | 2 | `RCNODE_SPK_PEAKS` (0x01), `RCNODE_SPK_COUNTS` (0x02) or both | servo |
| 0x1E | SRV_CMD | 19 | 9 x 16 bits, S1 first: 0 to 1000, or 0xFFFF for none | servo |
| 0x1F | SRV_TUN | 6 + 13n, 240 at most | the page tunnel ([The page tunnel](#the-page-tunnel)); not an `rcnode_ctl_t`: `rcnode_dec_tun()` | servo |
| 0x20 | SRV_THR | 6 | byte 1: seq; bytes 2 and 3: THROTTLE 0 to 10000 (`RCNODE_THR_MAX`); bytes 4 and 5: the outputs it drives, within 0x01FF, not 0 ([Throttle and page subscriptions](#throttle-and-page-subscriptions)) | servo |
| 0x21 | SRV_SUB | 6 | byte 1: slot 0 to 3; byte 2: page; byte 3: offset; byte 4: count 1 to 32, offset + count 32 at most (`LINK_MAX_REGS`); byte 5: period in steps of 50ms, 1 to 20, 0 ends the slot (then bytes 2 to 4 are not judged) | servo |
| 0x22 | SRV_STALL | 6 | bytes 1 and 2: the channels, within 0x01FF, 0 ends the rule (then bytes 3 to 5 are not judged); bytes 3 and 4: the threshold, 1 to 32767mA (`RCNODE_STALL_MA_MAX`); byte 5: windows in a row, 1 to 20 (`RCNODE_STALL_WINS_MAX`) | servo |
| 0x23 | SRV_ACCEPT | 1 | | servo |
| 0x24 | SRV_RUN | 4 | byte 1: `RCNODE_RUN_*`, 1 begin, 0 end, 2 begin under SRV_GRANT, 3 end with a port of the same row to follow under a grant of its own; bytes 2 and 3: the IOmcu's ARM value, not 0, with 1; 0 with 0 and 3; the run's number, not 0, with 2 | servo |
| 0x25 | SRV_TRIP | 4 | byte 1: the port, 0 to 8, or `RCNODE_TRIP_REPORT` (0xFF) for the report only; bytes 2 and 3: the INA3221 critical limit, 0 (the default, 4000mA) or 100 to 4000mA (`RCNODE_TRIP_MA_MIN`, `RCNODE_TRIP_MA_MAX`), 0 with 0xFF; every other value refused. Board 4's POWER `CRIT_MA` of that port, and `RCNODE_T_SRV_LIM` on STREAM on this link from then on | servo |
| 0x26 | SRV_GRANT | 18 | bytes 1 and 2: the run's number, not 0; byte 3: the port, 1 to 9; bytes 4 and 5: the IOmcu's ARM value, not 0; then `RCNODE_GRANT_MVS` (6) set points of 16 bits, 800 to 8400mV, 0 past the last, one or more. Sent only while the node's frame carries `RCNODE_SF_RUN_FREE` (0x2000) | servo |
| 0x27 | SRV_WHO | 17 | the panel's name for the node's screen: `RCNODE_UNAME_MAX` (16) characters of 0x21 to 0x7E, 0 past the last, one or more. Once a link, while the node's frame carries `RCNODE_SF_RUN_FREE` | servo |
| 0x28 | FRONT | 4 | byte 1: `RCNODE_FF_REVERSED` (0x01) or 0; bytes 2 and 3: the voltage factor, 1000 to 10000 in steps of 0.001 (`RCNODE_FACTOR_MIN`, `RCNODE_FACTOR_MAX`, `rcnode_factor_ok()`), or 0 with flags 0 to read only; every other value refused. `RCNODE_T_PWR_FRONT` on this link from then on | power |

The angle role takes RUN, OFF, CONFIG, NAME, ROLE, ZERO, LENGTH, AXIS,
ARC, OWNLEN and CAL; it
has no deep sleep and refuses SLEEP. ZERO makes the node's own screen read
0 at the angle it measures at the write; the frames keep the measured
angles, so the panel's zero stays the panel's. While the node warms up
(`RCNODE_ANF_WARMING`) it takes the write, sets no zero and sets
`RCNODE_ANF_ZERO_REFUSED` in its frames until a ZERO is taken or the link
ends. The write's acknowledgement only says the node queued it. A central
writes an owed ZERO only after a frame of the current link that carries
no `_WARMING`, never on a frame kept from a link before (the node may have
restarted). It owes the ZERO again when a frame newly carries
`_ZERO_REFUSED`: clear in the frame before on the link, or the link's
first frame. A node built before ZERO
refuses it by its operation (ATT error 0x13). LENGTH is the panel's: the
node shows the trailing edge's travel, LENGTH x sin(angle), with it while
the link stands, never stores it, and goes back to its own LENGTH setting
when the link ends or a LENGTH of 0 comes. The panel writes it only while
its own LENGTH is set, and 0 once after its LENGTH was cleared. A node
built before LENGTH refuses it by its operation (ATT error 0x13).

The servo role takes LANG, SRV_KA, SRV_STOP, SRV_ARM, SRV_SAFE,
SRV_PWREP, SRV_POWER, SRV_WINREP to SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB,
SRV_STALL, SRV_ACCEPT, SRV_RUN, SRV_GRANT, SRV_WHO and SRV_TRIP. SRV_STALL sets the node's stall stop: a channel
of the rule whose sense window's mean current is at the threshold or above
for that many windows in a row latches STOP, every output goes off and the
servo frame carries `RCNODE_SEV_STALL` (0x80), the channel in
`RCNODE_T_SRV_WIN`'s op fields (op 0x22, why 1 to 9). SRV_KA
is the panel's keep-alive: the node edges its
heartbeat wire while one without `RCNODE_KA_STOP` is younger than 300ms,
the link stands and the link is accepted. A SRV_KA with `RCNODE_KA_STOP`,
a SRV_STOP, a KEEPALIVE 300ms old and the link's end each latch the node:
no edge, every output off, until an ARM or an ACCEPT the node takes.
SRV_ACCEPT opens the node's card as an ACCEPT card: its 2s hold on the
node's screen accepts the link and ends a latch once the all-off writes
are answered and the STOP flag is clear, and arms nothing. The frame's arm
field reads SAFE meanwhile and `RCNODE_SF_ACCEPT_ASK` (0x0080) is set.
SRV_ARM arms
nothing by itself: it opens the node's ARM card, and only a 2s hold on the
node's screen hands it to the policy, which then accepts the link
(`firmware/node/main/servo/node_srv_ask.h`). The frame's arm field reads 4,
`RCNODE_SRV_ARM_ASK`, while the card waits. SRV_SAFE writes ARM 0 without
a latch. SRV_POWER switches the rail or one port: an OFF is taken on any
link, an ON only on an accepted one and under the rules of the node's own
screen; the central sends it after a 2s hold on its own screen. SRV_PWREP
starts the rail packet on the link. The node's policy is
`firmware/node/main/servo/node_srv_policy.h`. A node built before these refuses
them by their operation (ATT error 0x13), and a central built before them
never links a servo node; a node built before SRV_PWREP and SRV_POWER
refuses both the same way, and one built before SRV_WINREP refuses
SRV_WINREP to SRV_CMD so. SRV_KAT is SRV_KA with the central's clock,
which `RCNODE_T_SRV_WIN` echoes; a central sends it only after the node
took SRV_WINREP. SRV_SETMV, SRV_SOURCE, SRV_PEAKS and SRV_CMD are judged
by the node: a lower set point, SOURCE OFF and the node's own peaks are
taken on any link; everything else needs SRV_POWER's ON rule, a raise of
the running rail the hold flag, a SOURCE other than OFF a SAFE bench, and
a CMD a BENCH channel and an age under 150ms (`RCNODE_CMD_STALE_MS`).

**Servo node bond.** The servo node bonds with the panel by LE (Low
Energy) Secure Connections with Numeric Comparison; the other roles have
no security manager. The characteristics carry no encryption flag: the
node judges each CONTROL write by `rcnode_srv_bond_class()` and the link,
and refuses with ATT application error 0x80 (`RCNODE_ATT_BOND`), not
0x05, on which Android starts a pairing by itself.

| Class | Ops | Who sends it |
| --- | --- | --- |
| `RCNODE_BOND_ALWAYS` | SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP 0xFF, LANG | every central |
| `RCNODE_BOND_APP` | SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | a bonded central; an unbonded one while the node's APP MODE is on |
| `RCNODE_BOND_PANEL` | SRV_ACCEPT, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT, SRV_WHO | a bonded central only |

SRV_RUN is `RCNODE_BOND_PANEL`: the phone app does not send it, and the
RUN card's hold grants the run's later ARMs without a card.

A link is bonded when it is encrypted, authenticated (MITM-protected
pairing), bonded and its key has 16 bytes. The panel sends the second and
third classes only on such a link. Every servo frame names both on the
link it goes on: `RCNODE_SF_BONDED` (0x0200) is set while the node counts
that link as bonded, `RCNODE_SF_APP_MODE` (0x0400) while APP MODE is on. A
central reads from them which ops the node takes from it before it writes
one. The pairing and APP MODE are the node's
(`firmware/node/main/servo_ble/node_srv_bond.h`, `docs/Nodes-servo.md`).

**Remote CALIBRATE.** AXIS, ARC, OWNLEN and CAL let a central do what the
node's screen and console do. A value out of range is refused by the
decoder (ATT error). A node built before them refuses each by its
operation (ATT error 0x13). The rest is answered in the settings packet
(why, result). They are additive: `RCNODE_PROTO` stays 1. A session runs:

1. CAL START. Refused with why 4 BUSY while the node's own CALIBRATE or
   the console's `ang cal face` gathers. Otherwise the session owns the
   gathering; the node's screen shows `REMOTE CALIBRATION`, and its own
   CALIBRATE and the console's `ang cal` are refused.
2. CAL FACE k for each of the 6 faces, the board held still in that pose.
   A face is taken after 2000ms with its 40ms means within 8mg per axis,
   50 samples or more, the same rule as the screen's
   (`nang_cal_step()`). It begins again on a move (why 1, why_mg), on
   100ms without samples (why 2) and while the node warms up (why 3).
   state 3 TAKEN and its bit in have report it. A FACE while one gathers
   drops that one. A FACE refused (why 3, 5 or 6) leaves the face under
   way.
3. CAL SOLVE. Accepted: in force at once, kept in NVS (flag SAVED), dg
   calibrated, state 4. Refused: state 5, result and bad say why; the
   calibration before stays.
4. CAL CANCEL, or the link's end, ends the session; the calibration in
   force stays. The node queues each write it acknowledges with its link's
   generation and runs a link's end behind that link's writes and before
   the first write of the next link, whatever the queue's fill: a write
   acknowledged before the link dropped applies, then the link's end
   undoes what belongs to the link (a session, the
   panel's LENGTH, the settings report, CONFIG on STREAM). No write of an
   ended link applies after its end.

**Unbind.** The flag `RCNODE_ST_UNBIND` (0x0080) in STATUS says the
node's PWR key was held 10s: the central forgets the node, as its own
unbind does, and connects it no more. The node sends that STATUS at once
and ends the link 300ms later. A central that misses the STATUS connects
the node again after the end, as after any drop. A central built before
the flag keeps it unread.

The decoder refuses an unknown operation, another length than the
operation's, a RUN tag of 0, and a value out of range.
`rcnode_ctl_for_role()` says which role takes which operation. A power
node without a display takes LANG and ignores it; a node built before
LANG refuses it with ATT error 0x13. A power node keeps SHUNT through
restarts, names it in INFO at once and ranges its INA228 for it; 200µΩ
(`RCNODE_SHUNT_DEF_UOHM`, the MATEK I2C-INA-BM's) until one is written. A
node built before SHUNT refuses it with ATT error 0x13.

A node keeps NAME and I228 through restarts. A node built before them
refuses CONFIG and I228 by their operation (ATT error 0x13) and NAME by
its length (ATT error 0x0D). A stored name out of range reads as none. A power
node whose stored shunt or address cannot be read sends no value until it is
written: windows with n 0 and without `RCNODE_WF_ONLINE`, and the sensor state
`RCNODE_SENSOR_UNPROBED`. The shunt's sign is CONFIG with 0 for the shunt and
the agreed shunt, which `rcnode_shunt_sync()` answers with WRITE; the
address's is `RCNODE_WF_NO_ADDR`. The sensor state alone is neither: a held
I2C line stops the search for the part and leaves it `RCNODE_SENSOR_UNPROBED`.

A power node keeps RANGE through restarts; a stored value past 2 reads
as AUTO. `rcnode_adcrange_for()` turns the choice and the shunt into the
ADCRANGE that INFO names. The central sends RANGE only to a node whose
CONFIG sets `RCNODE_CF_RANGE`; a node built before RANGE would refuse it
by its operation (ATT error 0x13) and runs at the range INFO names. A
central built before RANGE keeps CONFIG's bits 1-3 unread.

A power node keeps FRONT through restarts; 1.000 and not reversed until one
is written. The MATEK I2C-INA-BM carries the pack's voltage to VBUS and takes
1.000. The XT90 board with the text BIFRC V1.1 divides it: measured 4.027 on
2S and 4.026 on 3S, and it measures a discharge as a negative current, so it
takes 4.030 and reversed, with 500µΩ for SHUNT. The node multiplies VBUS and
ENERGY by the factor and turns the sign of CURRENT and CHARGE before a value
leaves it, so `RCNODE_WF_PACK` and the sleep rule judge the pack's real
voltage. A change sets the part up again and counts an epoch. A node built
before FRONT refuses it by its operation (ATT error 0x13) and sends
uncorrected values; the central shows that the node needs the update and
corrects nothing itself, since a corrected node behind a correcting central
would be wrong by the factor again. A node whose stored factor and direction
cannot be read sends no value until FRONT writes them: windows with n 0,
without `RCNODE_WF_ONLINE` and with `RCNODE_WF_NO_FRONT`.

A power or balance node keeps ROLE through restarts (NVS namespace
"node", key "role") and restarts in it about 200ms after the write. It
refuses a role its image does not offer, a write while its role holds
it busy (a pack on the power node's XT60) and a write while a firmware
update transfers or installs, and ignores the role it runs already. The
node holds no run or recording of its own; the panel sends ROLE only
outside them. The servo node's image offers no other role. The update kind in
CONFIG names the image, not the role: a C6 node switched from power to
balance still takes the image of its kind, and the panel sends it that
kind's image from either node row (`devimg_node_image()`). A node built before ROLE
refuses it by its operation (ATT error 0x13).

**The shunt in step.** `rcnode_shunt_sync()` decides, from the panel's
setting, the node's shunt and agreed shunt and the two ages, what the
panel does after CONFIG: KEEP, WRITE (the panel's setting to the node),
ADOPT (the node's shunt into the panel's setting) or ACK (SHUNT with the
node's value, so the node marks it agreed). A change made only on one end
goes to the other; with changes on both ends the younger wins, a change of
unknown age is the oldest, and equal ages or two unknown go to the node.

#### The page tunnel

SRV_TUN carries up to 18 link frames (`shared/link/include/link_can.h`)
from a central to the servo node's IOmcu; `RCNODE_T_SRV_TANS` on STREAM
answers it (`rcnode_tun.h`). An SRV_TUN also counts as an SRV_KAT: its
flags and clock are a KEEPALIVE's.

| Bytes | SRV_TUN | `RCNODE_T_SRV_TANS` |
| --- | --- | --- |
| 0 | op 0x1F | header, type 0x54 |
| 1 | `RCNODE_KA_*` flags | |
| 2-3 | the central's clock, ms, low 16 bits | |
| 4 | tag, 1 to 255 (`rcnode_tun_tag_next()`) | |
| 5 | n, 1 to 18 | |
| 6 | frames from here, 13 bytes each | tag |
| 7 | | n answered, 0 to 18 |
| 8 | | status |
| 9- | | n answers, 13 bytes each |

A frame: the 29-bit identifier in 4 bytes, the DLC (data length code) 0 to
8 in 1 byte, then 8 data bytes, those past the DLC 0. The decoder refuses
n 0 or over 18, tag 0, a flag outside `RCNODE_KA_ALL`, an identifier over
29 bits and a DLC over 8 by their range, and a length other than 6 + 13n
by its length.

Status: DONE 0 (every frame answered, or the last answer is a NACK),
REFUSED 1 (frame n is not a one-frame READ or WRITE, or a write the node
does not let through), NO ANSWER 2 (frame n unanswered within 1000ms,
`RCNODE_TUN_ANSWER_MS`), DROPPED 3 (a STOP, the all-off writes, CONTROL or
the screen's OFF came first, or the link ended), BUSY 4 (another batch was
in flight; n 0), CLOSED 5 (frame n is a write and the gate is shut, or a
read on a link not accepted). The answer of 18 frames is 243 bytes and
needs an ATT MTU of 246; `rcnode_tun_n_for_mtu()` gives the most frames
for a smaller MTU, (MTU - 12) / 13. The node's side, which frames it lets
through and when, is [docs/Nodes-servo.md](../../docs/Nodes-servo.md#the-page-tunnel).

#### Throttle and page subscriptions

SRV_THR carries a central's THROTTLE to the servo node's IOmcu
(`rcnode_sub.h`). Its mask names the outputs the central means to drive;
the node takes it only when they are exactly the outputs its IOmcu drives
as throttles, since the IOmcu writes one THROTTLE to every one of them. A
seq equal to the last one taken is a repeat. The node writes a THROTTLE
younger than 150ms (`RCNODE_THR_AGE_MS`) and 0 from that age on; the
zero is latched, with `RCNODE_SF_THR_AGED` (0x0100) set in the servo
frame, until a THROTTLE of 0 is taken, the next ARM is taken or the link
ends. The first THROTTLE after an ARM is taken only when it is 0
(`RCNODE_SOY_THR_FIRST`, 15). After a SRV_GRANT that ended before its run did, a
THROTTLE and a higher set point are refused with `RCNODE_SOY_GRANT`, 16.

SRV_SUB asks the node to read a range of an IOmcu page once a period and
push it as `RCNODE_T_SRV_PAGE` on STREAM:

| Bytes | `RCNODE_T_SRV_PAGE` |
| --- | --- |
| 0-5 | header, type 0x55 |
| 6 | slot, 0 to 3 |
| 7 | status: DATA 0, ENDED 1 (a SUB of period 0), REFUSED 2 (why is `RCNODE_SOY_*`; the slot does not run), NACK 3 (why is the IOmcu's NACK code; the slot ended) |
| 8 | page |
| 9 | offset |
| 10 | n, the registers that follow: 1 to 32 with DATA, else 0 |
| 11 | why |
| 12-13 | age_ms: from the read's answer to the packet, 65535 at most |
| 14- | n registers, 16 bits each |

A read that is not answered leaves the last registers standing: the next
push repeats them with a larger age_ms. Nothing is pushed before the first
answer. `rcnode_page_stale_ms()` gives the age at which a central takes a
page as stale: 2 periods and 100ms. The encoder and the decoder refuse a
slot past 3, a status past 3, n over 32, registers with a status other
than DATA and DATA without them. A central that joins notifications cut
into 40-byte events takes the length from byte 10 (`rcnode_page_len()`).
The node's side is
[docs/Nodes-servo.md](../../docs/Nodes-servo.md#page-subscriptions).

### Advertising

- Legacy advertising, 29 bytes: flags 0x06, the service UUID in a complete
  list of 128-bit UUIDs, and manufacturer data: company 0xFFFF (the value
  left for tests and for no registered company), `r`, `c`, the protocol
  version and the role. A central that scans with duplicate filtering
  lists the node from this report alone.
- Scan response, 18 bytes: the complete name `rcbench-pwr-XXXX`,
  `rcbench-bal-XXXX`, `rcbench-srv-XXXX` or `rcbench-ang-XXXX` (the two address bytes printed
  last, upper-case hex). A node with its own NAME sends that name instead,
  up to 18 bytes (`rcnode_rsp_build_named()`); the role stays in the
  manufacturer data.
- `rcnode_adv_match()` takes a report's advertising or scan response. The
  manufacturer data names the role first, then the name. The service UUID
  alone matches with role 0. A structure whose length runs past the end
  refuses the report.
- `rcnode_adv_maker_role()` gives the role of the manufacturer data alone,
  0 without it: the balance node's and the angle node's scans list a node
  by it, never by a name.
- `rcnode_name_role()` takes a name a scan kept and gives the role its
  prefix names, 0 for another name.
- Role 3 (`RCNODE_ROLE_SERVO`), the servo node's ES3C28P, has its
  name and its advertising. `rcnode_adv_match()`, `rcnode_adv_maker_role()`
  and `rcnode_name_role()` give role 3 for it, so the panel's scan for
  servo nodes lists it by its manufacturer data and the scans for the
  other roles count it as hidden.
- Role 4 (`RCNODE_ROLE_ANGLE`) has its name and its advertising as well.
  `rcnode_adv_match()`, `rcnode_adv_maker_role()` and `rcnode_name_role()`
  give role 4 for it, so the panel's scan for angle nodes lists it by its
  manufacturer data and the scans for the other roles count it as hidden.

### The power node's windows

`rcnode_win_add()` takes one sample at a time with its time on a 64-bit
clock and closes a 20ms window when a sample of a later window arrives.
Windows are aligned to the node's clock: window k runs from k × 20000µs to
(k + 1) × 20000µs, and the closed window's `t_node` is its end cut to 32
bits. Windows without a sample between two are not sent. `rcnode_run_take()`
folds each closed window into the run extremes. `rcnode_run_step()` is one
sampler step: the window that closed in it first, then a RUN marker taken
in it, so a window from before the marker never enters the new run.

`rcnode_fits_mtu()` says whether a packet fits a link's ATT MTU less its
3-byte header. A notification past it is cut by the stack without an
error, so the node drops such a packet and counts it.

- No function allocates, blocks or keeps a global.

## Interface

`rcnode.h`:

```c
void         rcnode_uuid(uint16_t id, uint8_t out[16]);
size_t       rcnode_len(uint8_t type);
size_t       rcnode_enc_pwr_win(const rcnode_pwr_win_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_pwr_acc(const rcnode_pwr_acc_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_pwr_run(const rcnode_pwr_run_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_bal_report(const rcnode_bal_report_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_status(const rcnode_status_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_info(const rcnode_info_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_ang(const rcnode_ang_t *p, uint8_t *out, size_t cap);
size_t       rcnode_enc_srv(const rcnode_srv_t *p, uint8_t *out, size_t cap);
float        rcnode_ang_deg(int16_t cdeg);
float        rcnode_ang_g(uint16_t steps);
rcnode_err_t rcnode_decode(const uint8_t *b, size_t n, rcnode_pkt_t *out);
size_t       rcnode_enc_ctl(const rcnode_ctl_t *c, uint8_t *out, size_t cap);
rcnode_err_t rcnode_dec_ctl(const uint8_t *b, size_t n, rcnode_ctl_t *out);
bool         rcnode_ctl_for_role(uint8_t role, uint8_t op);
size_t       rcnode_enc_config(const rcnode_config_t *p, uint8_t *out, size_t cap);
bool         rcnode_uname_ok(const char *name);
bool         rcnode_i228_ok(uint8_t v);
bool         rcnode_len_ok(uint16_t mm);
rcnode_sync_t rcnode_shunt_sync(uint16_t panel, uint16_t node, uint16_t agreed,
                                uint16_t node_age_s, uint32_t panel_age_ms);
uint8_t      rcnode_seq_lost(uint8_t prev, uint8_t now);
int32_t      rcnode_t_diff(uint32_t later, uint32_t earlier);
int64_t      rcnode_sext40(uint64_t raw);
uint64_t     rcnode_energy_delta(uint64_t prev, uint64_t now);
int64_t      rcnode_charge_delta(uint64_t prev, uint64_t now);
bool         rcnode_acc_restarted(const rcnode_pwr_acc_t *prev, const rcnode_pwr_acc_t *now);
bool         rcnode_fits_mtu(uint16_t mtu, size_t len);
uint16_t     rcnode_v_field(int32_t uv);
void         rcnode_win_init(rcnode_win_t *w);
bool         rcnode_win_add(rcnode_win_t *w, uint64_t t_us, const rcnode_sample_t *s,
                            uint8_t keep_flags, rcnode_pwr_win_t *out);
void         rcnode_run_mark(rcnode_run_t *r, uint8_t tag);
void         rcnode_run_take(rcnode_run_t *r, const rcnode_pwr_win_t *w);
void         rcnode_run_step(rcnode_run_t *r, const rcnode_pwr_win_t *closed, int tag);
bool         rcnode_name(uint8_t role, const uint8_t addr[6], char out[RCNODE_NAME_MAX]);
size_t       rcnode_adv_build(uint8_t role, const uint8_t addr[6], uint8_t *out, size_t cap);
size_t       rcnode_rsp_build(uint8_t role, const uint8_t addr[6], uint8_t *out, size_t cap);
size_t       rcnode_rsp_build_named(uint8_t role, const uint8_t addr[6], const char *name,
                                    uint8_t *out, size_t cap);
bool         rcnode_adv_match(const uint8_t *ad, size_t len, uint8_t *role);
uint8_t      rcnode_adv_maker_role(const uint8_t *ad, size_t len);
uint8_t      rcnode_name_role(const char *name);
```

`rcnode_tun.h`:

```c
size_t       rcnode_enc_tun(const rcnode_tun_t *t, uint8_t *out, size_t cap);
rcnode_err_t rcnode_dec_tun(const uint8_t *b, size_t len, rcnode_tun_t *out);
size_t       rcnode_enc_tans(const rcnode_tans_t *a, uint8_t *out, size_t cap);
rcnode_err_t rcnode_dec_tans(const uint8_t *b, size_t len, rcnode_tans_t *out);
size_t       rcnode_tans_len(uint8_t n);
uint8_t      rcnode_tun_n_for_mtu(uint16_t mtu);
uint8_t      rcnode_tun_tag_next(uint8_t tag);
```

`rcnode_sub.h`:

```c
size_t       rcnode_page_len(uint8_t n);
size_t       rcnode_enc_page(const rcnode_page_t *p, uint8_t *out, size_t cap);
rcnode_err_t rcnode_dec_page(const uint8_t *b, size_t len, rcnode_page_t *out);
uint32_t     rcnode_page_stale_ms(uint8_t period);
```

## Use in another project

```cmake
add_subdirectory(protocols/rcnode)
target_link_libraries(my_target PRIVATE rcbench_rcnode)
```

Under ESP-IDF (Espressif Internet-of-Things Development Framework) the
folder is a component: name it in `EXTRA_COMPONENT_DIRS` and add `rcnode`
to a component's `REQUIRES`. The header compiles from C++.

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_rcnode` | the packets of the sensor nodes, whole, short and out of range |
| `test_rcnode_ang` | the angle node's packets, writes and advertising |
| `test_rcnode_cfg` | the node's settings: the CONFIG packet and its writes |
| `test_rcnode_srv` | the servo node's packets and which role takes which write |
| `test_rcnode_sub` | the throttle and the page subscriptions |
| `test_rcnode_tun` | the page tunnel |
| `test_rcnode_golden` | the bytes on the wire, frozen |
