# rpbb converter firmware

`firmware/rpbb` runs two 4-switch buck-boost converters on an RP2354B (RP2350B die)
and answers on one I2C (Inter-Integrated Circuit) bus as two TI TPS55285 (SLVSI72A):
converter 1 at 75h on I2C0, converter 2 at 74h on I2C1. Both I2C target interrupts run
on core 0 at one priority. Every board fact comes from the rpbb schematic; nothing of it
is measured on a board yet.

| Part | Where | What it does |
| --- | --- | --- |
| Register model | `protocols/tps55285` | registers 00h to 07h, multi-byte access, STATUS clear on read, EN reset |
| Register map | `core/rpbb_map.c` | VREF, INTFB, FB to the output voltage (capped at 15.0V), SR, CDC, IOUT_LIMIT, OCP_DELAY, OE, FPWM, DISCHG |
| Supervision, core 0 | `core/rpbb_sup.c`, `src/rpbb_app.c` | EN low: block off the bus, registers reset; OE 0 to 1: start request, sent once the target is gated; each host OE 0 write: stop request, also when a later OE 1 hides it; start refused by EN, open NTC or latch: OE cleared, an output above the target refuses nothing; braking stop: VLIM pulls the output down; STATUS flags and NINTk; output voltage and CDC held back until the VLIM level read back covers the set value plus CDC at 6.35A; 3 failed DAC read-backs in a row while running latch that converter |
| Control tick, core 1 | `core/rpbb_ctl.c`, `src/rpbb_core1.c` | every 9.973us: requests, fault policy, output disconnect sequence, both converters' control steps, discharge line |
| Control step | `core/rpbb_conv.c` | setpoint generator, mode selection, current and voltage loops, modulator (the plant simulator's rig runs the same step) |
| Limit DAC | `src/rpbb_dac.c` | MCP4728 trip levels, per-converter arming from the read-back; each PIO bus wait at most 300us |
| GPIO map and PWM | `include/rpbb_pins.h`, `src/rpbb_pwm.c`, `src/rpbb_adc.c` | layout pin swap: console RX on GPIO3 (UART0 RX, aux function), TX on GPIO32; converter 1 on slice 0 (GPIO0/1), converter 2 buck leg on slice 1 channel A (GPIO2) and boost leg on slice 5 channel B (GPIO11), all started in phase from one enable mask, slices 1 and 5 each fed by their own DMA channel from the same compare ring; TRIP_V2 on GPIO42, DCON2 on GPIO33; ADC0 VIN, ADC1 VOUT1, ADC3 ISNS1, ADC4 ISNS2, ADC5 VOUT2, ADC6 NTC1, ADC7 NTC2, ADC2 unused |
| Discharge | `core/rpbb_dis.c` | VLIM down from VOUT_PRE in 10mV to 0.1V steps, each waiting for its clamp time x VOUT x 8.8A / 1.8W, then DISCHk below 1.0V; a clamp run past 52.8mJ, 45J in one discharge or CLAMPk high for 10s opens DCON |

## Behaviour per converter

- Start: host OE = 1 with ENk high, no fault cause and the trip levels read back. DCONk
  closes 18ms before the legs may switch; the 3.9ms soft start begins at the measured
  output.
- Host OE = 0 stops switching and keeps the output connected, so a restart needs no
  new 18ms wait. With MODE.DISCHG = 1 the stopped output discharges through the clamp:
  VLIM steps down from VOUT_PRE, at most every 1ms, never while CLAMPk is high (the
  clamp carries more than 0.08A, 0.036A to 0.124A with the comparator offset). Steps
  are 0.1V where the clamp cannot conduct yet, then start at 10mV and adapt to the
  clamp energy of the last step (upper bound 8.8A x VOUT x CLAMPk high time t_h), so
  each pulse stays under the AOD4184A single-pulse limit (8.8A at 20.5V for about
  0.3ms: 52.8mJ). Each step waits for the longest t_h seen x VOUT x 8.8A / 1.8W (73 x
  t_h at 15V; twice after the first pulse). The clamp is linear, so its loss is C x
  VOUT x dV/dt; on the clamp model (`test_rpbb_dis`) 254uF to 47mF from 15V stay at or
  below 1.86W per step interval with pulses up to 13.4mJ; 254uF takes 171ms, 47mF
  3.2s. Below 1.0V DISCHk goes high. Aborts (DCON open, legs off): one CLAMPk run past
  52.8mJ, counted by core 1 every tick; 45J of clamp energy in one discharge (4.5W for
  10s); CLAMPk high for 10s without a break. While the discharge runs, CLAMPk is no
  over-voltage event. The discharge current flows backwards
  through the output shunt and reads 0 on the TP181A1. A start waits until VLIM is
  back above the target; DISCHk is low one tick before the legs switch again.
- ENk low stops the converter and opens DCONk within one tick; core 0 resets the
  registers and takes the block off the bus at its next step.
- The precision VOUT (ADS131M08) trims the target by up to +-0.5V while its frames are
  at most 1.99ms old; without fresh frames the trim returns to 0 and the converter
  regulates on the RP2354B reading of VOUT_PRE (1% divider). This is not a fault.
- A host start with MODE.DISCHG still 1 ends the discharge at once.
- A start with the output above the new target is taken at once, and OE never falls
  back to 0 on its own for it (project decision 2026-12-05, as a TPS55285): the soft
  start ramps down from the measured output. With FPWM 1 the boost leg returns the
  charge to VIN within the -1.0A clamp (12V to 5V without load on the plant); with
  FPWM 0, or more than that clamp takes, a braking stop follows and the discharge's
  VLIM steps pull the output down through the clamp, under the same interval and
  energy rules, until the stop ends below 112.7% of the target. From the first step
  until the VLIM level read back covers the target again, TRIP_Vk does not count
  (TRIP_Ik does), CLAMPk is no over-voltage event, and no start is sent.
- Faults latch both converters (D4) and clear both OE bits; a DAC read-back latch
  stops both too (project decision 2026-12-05). Three failed read-backs in a row take
  about 11ms at 100kHz (3.6ms per write and read-back; accepted by the project), and
  they block the core 0 main loop for that long while the I2C interrupts and the 1ms
  heartbeat watch run on; a host OE = 1 releases the
  latch once no cause is present. A braking overvoltage and a clamp event (CLAMPk) stop
  only their own output and resume. An NTC reading below -30.0C counts as open: that
  converter does not start, and a running one latches. The DAC levels stay as they are
  on a latch.

## Host suites

The suites are `test_rpbb_map`, `test_rpbb_ctl`, `test_rpbb_sup`, `test_rpbb_dis` and `test_rpbb_e2e`, which
drives both register models over their I2C adapters into two plant simulators: soft start
to 5.0V and 12.0V, a change to 9.0V, OE off and on, an EN reset, an overtemperature latch
and its release, and the DAC read-back count.

## Current limitations

- The control tick's run time for both converters on core 1 is not measured; the plan
  budgets 900 cycles (6us).
- FB_OVP, HICCUP, SPREADSPECTRUM, FSW and DISCHG_2 are stored and read back, not acted
  on: the 115% OVP stays on, a short circuit latches, the frequency stays 401.07kHz,
  DISCHG_2 changes nothing.
- A clamp pulse under the CLAMPk filter (10us at 8.8A: 88uC, under 0.88mF at a 0.1V
  step) is not seen; the steps then come every 1ms, at most 0.88mF x 15V x 100V/s =
  1.32W. The clamp's response to a VLIM step is not measured on a board.
- With FPWM 0 and no load, a pulled-down output ends below 112.7% of the target (5.58V
  for 5.0V on the plant), as a TPS55285 in PFM; a load takes the rest.
- No calibration storage: the CC6905 zero is the 1.650V default.
- `pwm A B` is refused while a converter runs; a converter asked to run gets its legs
  only after both compare ring halves hold control words (2 ticks).
- The console runs at most one command per main loop pass, between two supervision
  steps; the longest output (`help`, about 65ms at 115200 baud) delays a host's OE
  write by that long.
