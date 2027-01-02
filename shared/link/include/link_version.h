/**
 * @file
 * @brief The version of the link protocol this build speaks, what each minor
 *        added, and the first minors of what belongs to no page.
 *
 * A header of its own because every addition to a page raises the minor: the
 * files that compare versions are rebuilt by it, the users of the other
 * pages are not.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_VERSION_H
#define RCBENCH_LINK_VERSION_H

/**
 * @brief The protocol version is register 0 of page 0: the one thing a host
 * must be able to read from an IOmcu whose other pages it might not understand.
 *
 * Bump the major when a register changes meaning or a page is renumbered; bump
 * the minor when a page or a register is added at the end, which an older host
 * can ignore.
 *
 * Only the major has to agree for the link to come up and the bench to arm.
 * The panel reads the minor at link-up and sends nothing to a page the
 * IOmcu's minor does not have: SUPPLY from 4.3, SENSE and
 * SERVO_SENSE from 4.7, TONE from 4.8, and SENSE's output encoder (the
 * ENABLE bit LINK_SN_EN_AS5600 and registers 26 to 30) from 4.9, and
 * BIND_CFG, BIND_OUT and BIND from 4.10, and SERVO_WIN, SENSE's RESETS
 * and a signed CAP_HOLD_MA from 4.11, and KST from 4.12, and PROG, the port
 * fields of KST, CAP_ARM bit 11 and SUPPLY FLAGS bit 11 from 4.13.  From
 * 4.14 the servo programming page (KST, 0x32) plans a write after the
 * command's frame and reports LINK_KST_RESULT_PLANNING, _NO_PATH and _TOO_COMPLEX; nothing is sent
 * differently for it.  LINK_KST_OP_LEAVE and LINK_KS_W_LEAVE_MS go to an
 * IOmcu from 4.15 only.  From 4.16 CHAN_CFG and PROG refuse a slew
 * above 3000, and CHAN_CFG, OUTPUTS, BIND, SERVO and PROG refuse a write that would leave a PWM output with an endpoint longer
 * than its frame (out_pwm_pulse_max()); the panel states a port's range
 * before it switches the port's pulse on, which an older IOmcu takes
 * as well.  From 4.17 the
 * TONE page refuses a busy pin with LINK_NACK_BUSY and keeps BAD_VALUE for
 * a set-up no freed pin makes good; the panel offers the first frame again
 * after a BUSY only.  From 4.18 CONTROL's ARM names the roles it arms
 * (LINK_ARM_THROTTLE, LINK_ARM_SURFACE); the panel writes LINK_ARM_ALL to an
 * older IOmcu, which arms its whole bank on any non-zero ARM.  From
 * 4.19 the SERVO rate reaches the tester's target only (the standard servo
 * ports' surfaces, or the one programming port PROG's TARGET names) and a
 * TARGET change returns it to 0; the panel then counts the rate as 0 after
 * a TARGET change it saw, and as not known after a TARGET write that went
 * unacknowledged.  From 4.20 ARTWORK serves the board's drawing
 * (LINK_ART_DRAWING) with a hash of its payload in registers 7 and 8; the
 * panel reads ARTWORK from 4.20 only and draws an older IOmcu's board
 * from its shape page.  From 4.21 STATUS has 10 registers: registers 8 and
 * 9 count the CAN frames the IOmcu refused to decode; the panel asks
 * an older IOmcu for the 8 it has (LINK_ST_COUNT_V420).  From 4.22
 * UPDATE_CTL and UPDATE_DATA take a new IOmcu image over the link;
 * an older IOmcu refuses both with LINK_NACK_BAD_PAGE, which the panel
 * answers by saying a USB (Universal Serial Bus) load is needed.  From
 * 4.23 HITEC (0x34) runs raw Hitec wire transactions on a programming
 * port; an older IOmcu refuses it with LINK_NACK_BAD_PAGE.  From 4.24
 * HITEC takes the receive mode of a D series line in write register 23
 * (LINK_HT_W_RX_MODE); a 4.23 IOmcu refuses that write with
 * LINK_NACK_READ_ONLY and receives with the pull-up, which the panel says
 * on SETUP when the mode asked is PRECHARGE.  From 4.25 SENSE_MAP (0x35)
 * sets up to 4 INA3221 with a shunt and a watch target per channel, and
 * SENSE_WIN_A and SENSE_WIN_B (0x37, 0x38) carry every channel's last
 * window; an older IOmcu refuses the three with LINK_NACK_BAD_PAGE and
 * reads SENSE's one INA3221.  From 4.26 PROG has 28 registers: registers
 * 24 to 27 are each port's FUNC, the function its pin carries while no
 * wire page holds it; the panel reads the 24 an older IOmcu has and offers
 * a port SERVO PWM only.  From 4.27 SENSE_LIMIT (0x36) holds a
 * current limit per channel and flags each channel whose window passed
 * its limit; an older IOmcu refuses it with LINK_NACK_BAD_PAGE.
 * From 4.28 FUNC takes DSHOT150, DSHOT300 and DSHOT600 (plain DShot,
 * the port's channel a throttle) and FLAGS bits 12 to 15 say a port's
 * DShot is bound; an older IOmcu refuses those values with
 * LINK_NACK_BAD_VALUE, and the panel offers them from 4.28 only.  From
 * 4.29 the HITEC page holds SUPPLY (FLAGS bit 11, LINK_SP_PORT) from the
 * OPEN that takes a port to the CLOSE that gives it back; an older IOmcu
 * holds it only while a POWER runs, and the panel reads the bit either way.
 * From 4.30 the KST page takes LINK_KS_W_CMD_LEAVE on a REBOOT from
 * PROGRAMMING: the cycle ends in LEAVING for LINK_KS_W_LEAVE_MS before PWM.
 * An older IOmcu refuses the bit with LINK_NACK_BAD_VALUE; the panel sets it
 * from 4.30 only and sends an older IOmcu the REBOOT without the wait.
 * From 4.31 SUPPLY holds an OFF the panel writes while a programming port
 * holds it back from the module while the port writes to the servo's
 * memory, SUPPLY_PAGE_WRITE_WAIT_MS (10000ms) at most, and refuses the
 * port's own ON after it until the port lets go of SUPPLY; HITEC takes
 * LINK_HT_W_CMD_MORE.  An older IOmcu switches the module off at once and
 * refuses the bit with LINK_NACK_BAD_VALUE; the panel switches a held
 * supply off on an error from 4.31 only, and sets the bit from 4.31 only.
 * From 4.32 PROG_SUPPLY (0x39) switches the programming ports' own supply
 * on a board that has one; an older IOmcu refuses it with
 * LINK_NACK_BAD_PAGE.  From 4.39 STATUS sets fault bit 7
 * (LINK_FAULT_WATCHDOG) after a restart by the IOmcu's own watchdog; an
 * older IOmcu has no such watchdog and never sets it.  From 4.40 BENCH
 * sets flag bit 8 (LINK_BN_RPM_MAX_OVER) while the peak speed is above
 * RPM_MAX's ceiling of 65,535rpm; an older IOmcu never sets it, and the
 * panel reads its RPM_MAX of 65535 as 65,535rpm.  From 4.41 the bank has
 * 16 slots and 16 channels: CHANNELS_HI, CHAN_CFG_HI and OUTPUTS_HI
 * (0x3C to 0x3E) carry channels 9 to 16 and slots 9 to 16, BIND_CFG_HI
 * and BIND_OUT_HI (0x3F, 0x40) prepare them, BIND's LINK_BD_COMMIT_ALL
 * takes all four prepared pages as one, a slot's RANGE ends at channel 16
 * at the latest, and SENSE_MAP's WATCH names outputs 9 to 16
 * (LINK_SM_WATCH_OUT()).  An older IOmcu refuses the five pages with
 * LINK_NACK_BAD_PAGE and BIND register 2 with LINK_NACK_BAD_RANGE; the
 * panel sends them to a 4.41 IOmcu only.  From 4.41 as well IDENTITY has
 * 9 registers on the IOmcu (LINK_ID_ALL): registers 7 and 8 carry the
 * chip's revision and its boot ROM's version, and STATUS fault bit 8
 * (LINK_FAULT_CHIP_STEPPING) says a board 3 IOmcu found a chip before the
 * RP2350 A4 stepping and drives nothing; the servo node's IOmcu
 * (board 3) serves POWER (0x43, link_pages_power.h), PASS and PASS_STAT
 * (0x41, 0x42, link_pages_pass.h).  The panel reads
 * LINK_ID_COUNT registers of IDENTITY from every IOmcu and registers 7
 * and 8 from a 4.41 IOmcu only.  From 4.42 YGE_PROG and YGE_DATA (0x44,
 * 0x45, link_pages_yge.h) program a YGE ESC over its telemetry wire on a
 * programming port, and IDENTITY reports LINK_CAP_YGE; an older IOmcu
 * refuses both with LINK_NACK_BAD_PAGE.  From 4.43 LA_CTL and LA_DATA
 * (0x46, 0x47, link_pages_la.h) control the bench logic analyser and carry
 * its capture in the LA image (LINK_CAP_LA_IMAGE); the normal images and an
 * older IOmcu refuse both with LINK_NACK_BAD_PAGE.  From 4.50 IDENTITY has
 * 10 registers on the IOmcu (LINK_ID_ALL): register 9 carries the firmware's
 * release-candidate number (LINK_ID_FIRMWARE_RC); an older IOmcu refuses a
 * read of it with LINK_NACK_BAD_RANGE, and the panel then counts the rc as
 * unknown.  From 4.51 RX_CTL and RX_DATA (0x48, 0x49, link_pages_rx.h)
 * receive a receiver's bus on a programming port, and IDENTITY reports
 * LINK_CAP_RECEIVER; an older IOmcu refuses both with LINK_NACK_BAD_PAGE.
 * From 4.52 an OUTPUTS slot can be LINK_DRIVER_SBUS and SBUS_CTL (0x4A,
 * link_pages_sbus.h) holds its CH17 and CH18 bits and frame counts, and
 * IDENTITY reports LINK_CAP_SBUS_OUT; an older IOmcu and boards 3 and 4
 * refuse the page with LINK_NACK_BAD_PAGE and the driver number with
 * LINK_NACK_BAD_VALUE.  From 4.54 RX_CTL takes the operation REFORMAT
 * (link_pages_rx.h): the held port's line changes bus without the pin going
 * back to the port; an older IOmcu refuses the operation with
 * LINK_NACK_BAD_VALUE.
 * From 4.55 RX_PASS (0x4B, link_pages_rx.h) decodes the receiver's bus on the
 * IOmcu and drives the PWM outputs from its channels; an IOmcu with a minor
 * below 55 and boards 3 and 4 refuse it with LINK_NACK_BAD_PAGE.
 * From 4.56 the S.BUS count-to-pulse scale (sbus_scale_t) reaches the IOmcu:
 * RX_PASS ENABLE bits 1 to 2 for the decode and SBUS_CTL FLAGS bits 2 to 3
 * for the output (LINK_MINOR_SBUS_SCALE).  An older IOmcu refuses a scale
 * bit with LINK_NACK_BAD_VALUE and works in the FUTABA scale.
 * From 4.57 RX_CTL takes the bus 7 (LINK_RX_BUS_PPM), the PPM sum signal,
 * carried as the pin's edges (LINK_MINOR_RX_PPM); an older IOmcu refuses it
 * with LINK_RX_REF_BUS, and the panel does not send it there.
 * From 4.58 RX_PASS decodes bus 7 as well (LINK_MINOR_RX_PASS_PPM): the PPM
 * slots drive the mapped PWM outputs; an older IOmcu refuses ENABLE 1 on bus 7
 * with LINK_NACK_BAD_VALUE, and the panel does not ask it.
 * From 4.59 RX_CTL takes LINK_RX_BUS_FRAMES with SUMD and CRSF: the IOmcu
 * decodes the frames and serves the newest in RX_FRAME and RX_FRAW (0x4E, 0x4F,
 * LINK_MINOR_RX_FRAMES), and IDENTITY reports LINK_CAP_RX_FRAMES; an older
 * IOmcu refuses the bit with LINK_RX_REF_BUS and the pages with
 * LINK_NACK_BAD_PAGE.
 * From 4.60 RX_PASS decodes CRSF, bus 3 (LINK_MINOR_RX_PASS_CRSF); an older
 * IOmcu refuses ENABLE 1 on it with LINK_NACK_BAD_VALUE, and the panel does
 * not ask it.
 * From 4.61 the rbmod carrier's IOmcu (board 2) serves BOARD (0x50,
 * link_pages_board.h): the carrier's version, which decides the GPIO of each
 * programming port.  An older IOmcu refuses it with LINK_NACK_BAD_PAGE and
 * numbers its ports as V2 does; the panel does not ask it.
 * From 4.62 BUSTEL_CTL and BUSTEL_DATA (0x4C, 0x4D, link_pages_bustel.h)
 * poll a telemetry sensor on a programming port and hold its current and
 * voltage; IDENTITY reports LINK_CAP_BUSTEL.  An older IOmcu refuses both
 * with LINK_NACK_BAD_PAGE; the panel does not ask it.
 * From 4.63 SENSE register 7 is the INA228's front end, a voltage factor and
 * a current direction (LINK_MINOR_I228_FRONT, link_pages_sense.h), and BENCH
 * sets flag bit 9 (LINK_BN_CURRENT_REV) while the INA228's current is -0.5A
 * or less.  An older IOmcu refuses a register 7 other than 0 with
 * LINK_NACK_BAD_VALUE; the panel sends it 0 and marks the two rows.  An
 * older panel writes 0, factor 1.000 and no turn, and ignores the flag.
 * An IOmcu never asks the panel's minor; a page an older panel does not
 * know is a page it never writes.
 *
 * Frozen across majors.  Registers 0 to 6 of IDENTITY (LINK_ID_*) and the
 * two update pages keep their numbers, their layout and their meaning under
 * every later major, and an IOmcu of any later major answers them.  A
 * panel reads them before it compares majors, so a panel and an IOmcu
 * whose majors differ still find out what the other runs and can still move
 * the IOmcu to the panel's own image.  Changing one of them is not a
 * major change; it is a new page.
 */
#define LINK_PROTOCOL_MAJOR 4u
/** @brief The minor this build speaks: 63, with the INA228's front end
 *         (LINK_MINOR_I228_FRONT) after the telemetry sensor
 *         (LINK_MINOR_BUSTEL, 62), the carrier's version
 *         (LINK_MINOR_BOARD_REV, 61), CRSF in RX_PASS
 *         (LINK_MINOR_RX_PASS_CRSF, 60), the frames decoded on the IOmcu
 *         (LINK_MINOR_RX_FRAMES, 59), the PPM bus in RX_PASS
 *         (LINK_MINOR_RX_PASS_PPM, 58), the PPM bus of RX_CTL
 *         (LINK_MINOR_RX_PPM, 57), the S.BUS scale (LINK_MINOR_SBUS_SCALE,
 *         56), RX_PASS (LINK_MINOR_RX_PASS, 55) and the RX_CTL operation
 *         REFORMAT (LINK_MINOR_RX_REFORMAT, 54). */
#define LINK_PROTOCOL_MINOR 63u

/**
 * @brief The first minor that answers LINK_OP_READ_HELD.
 *
 * A read of LINK_READ_REGS_MAX registers keeps the registers after them, and
 * a READ_HELD reads those: a page wider than one 4-frame reply is two
 * exchanges and one state (link_read_split()).  An older IOmcu does not know
 * the op and leaves the frame unanswered, so the panel reads a wide page in
 * one exchange from it.
 */
#define LINK_MINOR_READ_HELD 35u

/**
 * @brief The first minor that takes numbered exchanges and answers a repeat
 *        from its copy (link_dev_dispatch()).
 *
 * The exchange number is bits 7 to 5 of a frame's offset field (link_can.h).
 * An older IOmcu refuses such a frame as a window past the end of a page, so
 * the panel numbers its requests, and repeats a lost answer's request, on a
 * 4.37 or later IOmcu only.
 */
#define LINK_MINOR_REPEAT 37u

#endif /* RCBENCH_LINK_VERSION_H */
