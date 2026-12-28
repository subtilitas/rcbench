# Supply, pack and monitors

The parts of research group B: R5 (board power input and rails), R6 (the
servo supply and the port switches), R7 (the charger and the bench's own 2S
pack; 2S is two cells in series) and R8 (current and voltage monitors and the
motor shunts). This page records the selected parts, alternatives, stock and
reasons for each choice, based on the reports from round 1 under `hardware/research/round1/`
and `hardware/research/round1/selection.json`. [Parts](Parts.md) has one row per part with every
stock field. [Power](Power.md) keeps the comparison
of 2026-09-01 that seeded R6 to R8.

**Availability was checked on 2026-09-29.** The stock figures describe
that date only. `python3 tools/jlc_stock.py --check 5` reads them again.

P2 to P6 are the phases of [Research](Research.md#agent-layout): P4 the
verifiers, P5 the cross-category check and P6 the completeness check. T1 to T6 identify its tasks, and names beginning with FU- identify follow-up tasks. S, F, Q and V followed by a number identify questions to the project, cited with the corresponding answer. Figures that no P4 verifier checked again are marked not verified. Alternatives below rank 1 are not verified by P4; their figures come from the revised ranking.

## Summary

| Need | Part | Package | JLCPCB / Digi-Key stock, 2026-09-29 | Reason |
| --- | --- | --- | --- | --- |
| Source selection | LM74800QDRRRQ1 (Texas Instruments), 2 a board | WSON-12 | 3105 / 7634 | a two-input ideal-diode OR with the DC (direct current) path gated by undervoltage, one controller per input |
| 3.3V logic buck | LMQ66430MC3RXBRQ1 (Texas Instruments) | VQFN-14, 2.5 × 2.5mm | 671 / 13558 | rank 1 on output accuracy, stated across the input range and a junction temperature of −40 to 150°C; 3A against a load of 1.36A. The second RP2354B adds 321mA at most (project, 2026-09-30): 1,411mA, 1.76A with R5's 25% margin (`hardware/research/round1/T3/006-P2-R5.json`) |
| 5V rail | TPS62933DRLR (Texas Instruments) | SOT-583 | 36974 / 63937 | 3A against a load of 2.5A; rank 1 on stock at both vendors |
| Display supply | TPS259474ARPWR (Texas Instruments) | VQFN-10 | 331 / 125 | true reverse blocking, and a circuit breaker with auto-retry that turns a cable short off |
| Encoder 12V supply | TPS55288RPMR (Texas Instruments) | VQFN-26 | 5183 / 5262 | integrated switches and a stated output current limit; it needs the I²C (Inter-Integrated Circuit) address opposite the TPS55285's |
| Port supply switch | TPS259474LRPWR (Texas Instruments), 20 a board | VQFN-10 | 3795 / 40352 | a latch-off circuit breaker, 3.96 to 4.84A, which matches "every stop latches; nothing switches back to ARMED on its own". Its VIN of 2.7V at least misses the project's 0.8V lowest rail (V55, 2026-09-30) |
| I/O (input/output) expander | MCP23017T-E/SS (Microchip), 2 a board; 3 in the draft [pin map](Pins.md) | SSOP-28 | 6606 / 17187 | eight addresses, 0x20 to 0x27, and a hardware RESET pin |
| Pack charger and power path | BQ25713RSNR (Texas Instruments) | QFN-32 | 301 / 2103 | meets every charger value; its NVDC (narrow voltage direct current) path runs the board from USB-C (Universal Serial Bus Type-C) with the pack flat |
| Cell balancing, pack overcurrent protection and bench pack balance lead | MAX17320G22+ (Analog Devices) | QFN-24 | 578 / 355 | balances on its own from its non-volatile memory at the required 50mA average |
| Charger input limit | FUSB303BTMX (onsemi) | X2-QFN-12 | 5194 / 4224 | a dead-battery Rd, the pull-down resistor a USB-C sink presents with no power; runs from VBUS (the USB supply line) down to 2.85V, and its GPIO (general-purpose input/output) outputs set the charger's limit with no firmware |
| Onboard shunt | BVR-Z-R0002-1.0 (Isabellenhütte) | 4026 | 359 / 11190 | rank 1 on accuracy: its path error is 0.50A of 1.5A at 150A; four-terminal Kelvin |
| Onboard shunt temperature sensor | MCP9808T-E/MS (Microchip) | MSOP-8 | 764 / 21589 | ±0.5°C at most from −20 to 100°C; its addresses, 0x18 to 0x1F, sit outside the monitor block 0x40 to 0x4F |
| External shunt, off the board | WSBE8518L1000JKA2 (Vishay) | 8518 busbar | none / 418 | rank 1 on accuracy: its path error is 0.73A of 3A at 300A. No second source: see [Not known](#not-known) |
| Port current monitor | INA3221AIRGVR (Texas Instruments), 7 a board | QFN-16 | 8704 / 67241 | the project's fixed input, kept whatever a research run returns (project, 2026-10-03), 7 parts for 20 ports |
| Port shunt | ERJ-6CWDR010V (Panasonic), 20 a board | 0805 | 4062 / 12302 | passes with the INA3221; a ±0.5% part, rank 1 on stock at both vendors |

The three fixed or held inputs in group B are not recorded as selected parts:
the servo supply TPS55285VALR is refuted on its ambient range, the motor
monitor INA238AIDGSR fails the stock gate at both vendors, and no 18650 cell
is selected. Each is under [Not known](#not-known). The project keeps the
TPS55285, fixes the INA228AIDGSR in place of the INA238, and names an SLS
XTRON 3000mAh 2S1P pack for the bench (2026-09-30).

## R5: board power input and rails

| Function | Rank 1 | Alternatives |
| --- | --- | --- |
| Reverse-polarity protection | LM74800QDRRRQ1, not requalified by FU-B3 | LM74810QDRRRQ1, LM74800MDRRR; not verified |
| Overvoltage protection | no part in selection.json; FU-B3's re-rank ranks LM74800QDRRRQ1 first | LM74810QDRRRQ1, LM74800MDRRR; not verified |
| Inrush limiting | LM74800QDRRRQ1, not requalified by FU-B3 | LM74810QDRRRQ1, LM74800MDRRR; not verified |
| Source selection | LM74800QDRRRQ1 | LM74810QDRRRQ1, LM74800MDRRR; not verified |
| Pack disconnect | no part | none |
| 3.3V logic buck | LMQ66430MC3RXBRQ1 | LM61460AFSQRJRRQ1, LMR43620MSC3RPERQ1; not verified |
| 5V rail | TPS62933DRLR | TPS563300DRLR, LMR51430YFDDCR; not verified |
| Display supply | TPS259474ARPWR | TPS259470ARPWR, TPS259474LRPWR; not verified |
| Receiver supply | no part | none |
| Encoder 12V supply | TPS55288RPMR | LM5175PWPR, LM5176PWPR; not verified |
| 2S pack connector | no part | a connector, round 2 |
| Logic supply from the RP2354B's USB port | no part | none |

The LM74800QDRRRQ1 on each input handles reverse-polarity
protection, overvoltage cut-off, inrush limiting and source
selection, so those functions require no additional part.

## R6: servo supply and port switches

| Function | Rank 1 | Alternatives |
| --- | --- | --- |
| Servo supply | TPS55285VALR, the held fixed input, refuted on its ambient range; no part selected | MP4246GVE-0000 (project, 2026-10-08): output from 1V, not 0.8V; no I²C read-back; see [Power](Power.md#mp4246); not verified |
| Servo supply inductor | no part in selection.json; FU-B3's verifiers confirm SRP1265A-4R7M | ETQP5M4R7YFC, ASPIAIG-Q1010-4R7M-T; not verified |
| Port supply switch | TPS259474LRPWR | TPS259470LRPWR, TPS259470ARPWR; not verified |
| I/O expander | MCP23017T-E/SS | TCA6416APWR, TCA6424ARGJR; not verified |
| Port voltage ceiling | no part | none |

The MCP23017 drives 26 outputs: 20 port-switch enables, 5 bias selectors and
1 converter enable (V119), 16 lines a part.

## R7: charger and bench pack

| Function | Rank 1 | Alternatives |
| --- | --- | --- |
| Pack charger | BQ25713RSNR | BQ25703ARSNR, BQ25723RSNR; not verified |
| Cell balancing | MAX17320G22+ | BQ29209DRBR, BQ40Z50RSMR-R2; not verified |
| Power path | BQ25713RSNR | BQ25703ARSNR, BQ25723RSNR; not verified |
| Charger input limit | FUSB303BTMX | TUSB321AIRWBR, TUSB321RWBR; not verified |
| Pack cells | the project names an SLS XTRON 3000mAh 2S1P pack from Stefansliposhop (2026-09-30); round 1's INR-18650-P30B (Molicel) passes every check and is not used | none |
| Pack overcurrent protection | MAX17320G22+ | BQ40Z50RSMR-R2, BQ28Z610DRZR; not verified |
| Bench pack balance lead | MAX17320G22+ | BQ40Z50RSMR-R2, BQ28Z610DRZR; not verified |

## R8: monitors and shunts

| Function | Rank 1 | Alternatives |
| --- | --- | --- |
| Motor monitor | INA238AIDGSR, the fixed input, refuted on stock; the project fixes the INA228AIDGSR in its place (2026-09-30), stock not read | INA238AQDGSRQ1, the same die: Digi-Key 5024, JLCPCB 1 with a presale count of −115; not verified |
| Onboard shunt | BVR-Z-R0002-1.0 | BVE-M-R0002-1.0, WSLP2726L2000FEA; not verified |
| Onboard shunt temperature sensor | MCP9808T-E/MS | STTS22HTR, TMP116AIDRVR and 2 others; not verified |
| External shunt | WSBE8518L1000JKA2 | BAS-M-R0001-R-5.0, WSBS8536L1000JK60, neither a second source; not verified |
| External shunt sense input | no part; the project sets 1kΩ in series with each input and a low-capacitance TVS (transient-voltage-suppression) diode behind them (2026-09-30) | INA238AIDGSR refuted; the INA228's rating against V179 not read |
| Port current monitor | INA3221AIRGVR | INA226AIDGSR, INA237AIDGSR; not verified |
| Port shunt | ERJ-6CWDR010V | PE1206DRM470R01L, PA1206DRE470R01Z; not verified |
| Servo rail monitor | no part | none |

## Power budget

P5's budget from T5, upheld by its critic
(`hardware/research/round1/T5/002-P5.json`,
`hardware/research/round1/T5/004-P5-critic.json`). The following exceed their limits: the
servo rail, cell rating, pack protection, motor overcurrent path
and shared-part stock of INA238AIDGSR. The project's SLS XTRON pack passes
the cell rating on its vendor-stated 90A (2026-09-30).

| Budget | Value | Within its limit |
| --- | --- | --- |
| Current, 3.3V logic rail | LMQ66430MC3RXBRQ1 rated 3A against 1.36A; with the second RP2354B, against 1.76A | yes |
| Current, 5V rail | TPS62933DRLR rated 3A against 2.5A: the display's 1.5A continuous and 2A peak, and the load-cell excitation's 51mA, with a margin | yes |
| Current, servo rail | TPS55285VALR fails its ambient range at the pack floor: 6.0V in, 8.4V and 4.0A out, 50°C ambient. Its junction reaches an estimated 89 to 179°C against a 125°C recommended maximum (150°C absolute maximum); the datasheet gives no loss figure for the IC (integrated circuit) at that point | no |
| Current, display supply | the TPS259474ARPWR breaker trips from 2.25 to 2.75A, above the display's 2A peak | yes |
| Current, encoder 12V supply | TPS55288RPMR against an assumed 100mA at 12V; the encoder's own current (V102) is not found | yes |
| Pack current | 12.23A at the 6.0V floor: 10.02A for the servo supply (53.3W through 88.7%), 1.30A for the display through the 5V rail (7.5W through 96.0%), 0.91A for the 3.3V rail, the encoder supply and the load-cell excitation. The project lets every converter run to its limit from the pack (2026-09-30): at the 6.0V floor the four converters and the other loads draw about 49.7A at an assumed 90%, nominal, against the pack's 90A; R5 sized the pack path and R7 the pack protection for 12.23A | yes in T5, at 12.23A |
| Cell rating | INR-18650-P30B: 30A continuous a cell against 12.23A, 2900mAh at least; no cell is selected in T5, because it is sold only at Liion Wholesale and not at Digi-Key. The project's SLS XTRON pack: 30C, a C rate of 30 times its 3.0Ah capacity, 90A continuous, against 12.23A (vendor page, 2026-09-30), and against about 49.7A with every converter at its limit (project, 2026-09-30). The 49.7A is nominal, at an assumed 90%: no efficiency is guaranteed and the converters' inductor clamps have no maximum, so the draw has no upper bound until the pack protection's overcurrent threshold is set at or below 90A (a follow-up of R7) | no in T5; for the project's pack, yes against 12.23A, not shown against the draw with every converter at its limit |
| Pack protection | MAX17320G22+'s thresholds are set against 12.23A and the cell's rating (V150). The project's pack is rated 90A continuous. Its vendor page states no cell or temperature limit; the project sets 3.0V a cell (F9) and 0°C to 55°C for it (2026-09-30), and the thresholds against them are a follow-up of R7's | no |
| ESC (electronic speed controller) pack node clamp | no clamp part: every TVS diode read clamps at 113 to 126V at 12 to 13A, above the 85V ceiling. The pack switch's controlled turn-off holds the node instead: 11 to 45 mJ on the pack leads and 5.6 to 22.5 mJ on the switch-to-ESC leads (V45, V54) | yes |
| Alert pins | 0 GPIO: no monitor's ALERT output is wired, and the firmware checks every sample. The ALERT outputs of the servo supply temperature sensors, an MCP9808T-E/MS beside each of the 4 TPS55285 the project added on 2026-09-30, are wired to their converters' switch-off through a latch the operator clears and take no GPIO either ([IOBoard](IOBoard.md)). The project wires the monitors' alert outputs to the main IOmcu of two (2026-09-30): each INA3221's critical and warning outputs and each INA228's ALERT, open-drain and shared, 3 lines at least, 16 unshared, combined by 3 CD4082 AND gates, and a parallel-in, serial-out shift register that names the part on 3 lines (load, clock and data): 6 lines against 16. P5 counts them for the main IOmcu | yes in T5, at 0 GPIO; the wired lines not counted |
| Motor overcurrent path | at most 20ms from detection to the firmware's switch to SAFE (V158, V159). No path from the detection to the ESC pack switch: the switch opens only when the heartbeat stops, 155 to 185ms after the last edge with a 200ms deadline, or at the operator's latch clear (V160) | no |
| Shared-part stock | BQ25713RSNR (charger and power path) and MAX17320G22+ (three functions) at 1 placement, gate 50: each passes. INA238AIDGSR at 2 placements, need 10, gate 50: JLCPCB 0 with a presale count of −99, Digi-Key 0 | no for INA238AIDGSR |

## Not known

Each item and its evidence are reported as open. Any additional part must be selected in a follow-up for its research category. Passives, connectors and protection for the signal, sensor, balance-lead, link and heartbeat connectors belong to round 2 ([Research](Research.md#scope)).

- R8, INA238AIDGSR, a shared-part stock shortfall: not known how it is sourced. The fixed-input motor monitor serves the onboard-shunt path and the external-shunt sense path, 10 units for 5 boards (2 placements). It fails sourcing rule 4 at both vendors: JLCPCB stockCount 0 and canPresaleNumber −99, Digi-Key 0, with no rule-5 route, read again at 2026-09-29T17:18:33Z (`hardware/research/round1/FU-B3/017-P4-stock-R8.json`, `FU-B3/023-adjudicator-R8.json`). The INA228 alternate footprint failed rule 5 on the figures of 2026-09-01. selection.json keeps no part for either function. The project fixes the INA228AIDGSR (2026-09-30), which returns to stock soon, as the project states; its stock is not read.
- R8, external shunt sense input, a second failure of INA238AIDGSR: not known. Beyond the stock, its differential input is rated −40V to +40V only, and its filter guidance allows too little series resistance on a 5mA pin to survive the required 85V fault of a mis-plugged or shorted sense lead (V179) (`FU-B3/021-P4-datasheet-R8.json`, `FU-B3/024-adjudicator-R8-2.json`). The sense leads need another clamp or isolation approach. The project fixes the INA228 without further research on the monitor, and protects the sense leads with 1kΩ in series with each input and a low-capacitance TVS behind them (2026-09-30). The INA228's rating against the 85V fault, the error 1kΩ adds to its reading and the protection's parts are not known; the INA238's datasheet allows at most 100Ω of filter resistance (SLYS025B 7.1.4).
- R6, TPS55285VALR, a rail conflict on temperature: not known whether it holds. At the pack-floor corner (6.0V in, 8.4V and 4.0A out, 50°C ambient) its estimated junction temperature spans 89 to 179°C against the 125°C recommended maximum, because its datasheet gives no IC-loss curve there. The refutation stands (`FU-B1/030-adjudicator-R6.json`, carried unchanged in `FU-B3/011-rerank-R6.json`). The part is a fixed input and is reported, not replaced; selection.json keeps no part for Servo supply and carries no note that sets it apart from an ordinary open function. The project keeps the part and uses three, one for each servo rail (2026-09-30): 4 to 6.35A is a short peak for one servo, a heatsink cools each, and an MCP9808T-E/MS beside each switches its rail off when it runs hot, which bounds a sustained current from several servos ([IOBoard](IOBoard.md)). A follow-up of R6 must determine the continuous current one converter can sustain at this operating point.
- R7, pack cells, a sourcing-rule conflict that the project resolves by naming the pack: an SLS XTRON 3000mAh 2S1P pack from Stefansliposhop, which sourcing rule 1 names (project, 2026-09-30). INR-18650-P30B (Molicel, S9) passes every technical, stock and lifecycle check, with 6529 at Liion Wholesale (2026-09-29T17:21:44Z), but sourcing rule 1 buys a part off the board at Digi-Key, and Digi-Key's API (application programming interface) carries no 18650 cell from an S9 maker (V151) (`FU-B3/016-P4-stock-R7.json`, `FU-B3/004-P2-R7.json`). The pack-protection thresholds follow the cell (V150): the project sets 3.0V a cell and 0°C to 55°C for the pack, read from an NTC taped at the center of the cells (2026-09-30), and the thresholds against them are a follow-up of R7's.
- R7, pack cells, the selection record: selection.json keeps no part for Pack cells although both FU-B3 verifiers confirm INR-18650-P30B with no adjudicator against it (`FU-B3/016-P4-stock-R7.json`, `FU-B3/019-P4-datasheet-R7.json`). It is not known whether the omission results from the vendor restriction above or from how selection.json was assembled.
- R8, the motor overcurrent path to the ESC pack switch: no hardware actuation path exists, so its time is not known. The IOmcu can only switch the outputs to SAFE, at most 20ms after the averaged sample (V158, V159); the pack switch opens only when the heartbeat stops (155 to 185ms, 200ms deadline) or the operator clears the latch, and the overcurrent detection drives neither (V160, project, 2026-09-28; `FU-B3/005-P2-R8.json`).
- R6 and R7, FUSB303BTMX and MCP23017T-E/SS, an I²C address omission: not known whether they collide. The FUSB303's 7-bit address is 0x21 or 0x31, set by its ADDR/ORIENT pin, and 0x21 is inside the 0x20 to 0x27 block P5 reserves for the 2 MCP23017 expanders. No return checks the pair on one bus (onsemi FUSB303 datasheet, Table 4, read by the P5 critic at 2026-09-29T17:58:39Z; `FU-B3/019-P4-datasheet-R7.json` records no FUSB303 address).
- R8, INA3221AIRGVR, the servo current sample period: not known which period the budget uses. P5 assumed 20ms, the motor monitor's reading window of V158. The tree gives 5ms a channel for the port current (V173: "Protections" in `docs/Servo.md`, `SAMPLE_MS` in `test/host/test_servo_limit.c`). Against 5ms, 4 INA3221 on one bus take 4.84ms of conversion, a margin of 0.16ms, and the servo current abort's worst-case latency is understated (`FU-B3/005-P2-R8.json`, `FU-B3/021-P4-datasheet-R8.json`). The specification states that the sample rate each port monitor needs is not stated ([IO board](IOBoard.md#power)), and V173 gives 5ms; which holds is not known.
- R5, pack disconnect: not known; no part qualifies. No candidate for the 2S pack's hardware disconnect at the 3.0V a cell floor of F9 passes every value: the R5460 family fails an open balance lead (V107), the reconnect condition (V93, V94) or the per-cell floor (V95), and MAX17320G22+ states no open-cell-tap detection (`FU-B3/002-P2-R5.json`).
- R6, port voltage ceiling: not known; no part qualifies. No candidate meets the HV (high-voltage) trip band (off by 8.70V, allowed from 8.53V, inside ±0.99%, V128) together with the latch that stays off until an operator or firmware action (V130). TPS3701 and TLV6710 release on their own; TLV6700, TPS3700 and the TPS3703 family have a trip band of about 1.0 to 1.2% over temperature (`FU-B3/003-P2-R6.json`).
- R8, INA238AIDGSR as a hard stock blocker: the motor monitor has no part while the fixed input fails rule 4 live on 2026-09-29, JLCPCB stockCount 0 and canPresaleNumber −99 against a gate of 50, Digi-Key 0 on every packaging. Not known when stock returns. The project fixes the INA228AIDGSR in its place (2026-09-30).
- R6, Servo supply, the standing refutation on its ambient range: at the worst-case point (4.0A at 8.4V from 6.0V, 50°C) the datasheet gives no IC loss and no guaranteed efficiency, so a junction at or under 125°C is not shown; the adjudicator's bound spans 89 to 179°C. Not known; reported as an open thermal-margin question.
- R5, overvoltage protection, the selection record: selection.json keeps no part and no not-requalified note, although LM74800QDRRRQ1 was confirmed by both P4 verifiers in T3 (`T3/031-P4-stock-R5.json`, `T3/032-P4-datasheet-R5.json`) and FU-B3's re-rank states that the same part serves reverse polarity, inrush and source selection (`FU-B3/010-rerank-R5.json`). Not known whether the omission is deliberate.
- R6, servo supply inductor, the selection record: selection.json keeps no part, although both FU-B3 verifiers confirm SRP1265A-4R7M (4.7µH, 28A saturation, 8.4mΩ DC resistance at most, −55 to 150°C) with no adjudicator against it (`FU-B3/015-P4-stock-R6.json`, `FU-B3/020-P4-datasheet-R6.json`). It is not known why the confirmed part is absent from the selection record.

## Not verified

For each function below, either no verified run selected a part or the part
has not been requalified. The project accepted each as open (project, 2026-09-29).

- R5: reverse-polarity protection (LM74800QDRRRQ1 not requalified by FU-B3). Not verified.
- R5: overvoltage protection. No part in selection.json; not verified.
- R5: inrush limiting (LM74800QDRRRQ1 not requalified by FU-B3). Not verified.
- R5: pack disconnect. No part; not verified.
- R5: receiver supply. No part; not verified.
- R5: 2S pack connector. A connector, round 2; not verified.
- R5: logic supply from the RP2354B's USB port ([IOBoard](IOBoard.md#power), marked R5). No part; not verified.
- R6: Servo supply. The held TPS55285, refuted on its ambient range; not verified.
- R6: Servo supply inductor. No part in selection.json; not verified.
- R6: Port voltage ceiling. No part; not verified.
- R7: Pack cells. No part selected; not verified.
- R8: Motor monitor. The held INA238, refuted; not verified.
- R8: External shunt sense input. No part; not verified.
- R8: Servo rail monitor. No part; not verified.
- R8: External shunt (no second source). WSBE8518L1000JKA2 has no alternate, so rule 5 has no route; not verified.

The following group B figures remain unverified because no P4 verifier confirmed them:

- R6: figure found V129, not confirmed in FU-B3; not verified.
- R8: figure P2 report: BVR market introduction, not confirmed in FU-B3; not verified.
