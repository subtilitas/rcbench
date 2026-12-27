/**
 * @file
 * @brief The HITEC page's classic entry decoder (shared/outputs/hitec_port.c,
 *         protocol 4.47, LINK_HITEC_DEC_ENTRY): a POWER whose LISTEN takes both
 *         `+` of a classic servo, the first answered, decoded on the IOmcu.
 *
 * The driver and the servo are the rig's model (hitec_port_rig.h); the
 * console's `dec=e:` names the decoder.
 *
 *
 * Under test:
 *  - the decoder taken on a classic LISTEN and POWER only: refused with
 *    RANGE on a SEND, on a D series line, as DECODE 5 and with bit 3;
 *  - a POWER that runs the entry: both `+`, the answer, VALUE the
 *    spacing in ms, the decoder in CAP bits 12 to 14;
 *  - the second `+` at 125ms and 1000ms after the first, and 1us outside;
 *  - the window at its limit: the second `+` heard with the last us of
 *    waiting, a byte too few with 1us less;
 *  - a stop during the entry's LISTEN cuts it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_port_rig.h"
#include "link_pages_hitec.h"

#include "hitec_session.h"

/* A classic servo on the line, its first `+` 59ms after the ON. */
static void classic_servo(uint32_t next_us)
{
    open_classic();
    g_drv.c_entry = true;
    g_drv.boot_byte = HITEC_C_ACK;
    g_drv.boot_ns = 59000000u;
    g_drv.next_us = next_us;
}

/* The entry's POWER staged with a window of @p window_us and sent. */
static uint8_t entry_power(uint32_t window_us)
{
    stage_listen(window_us, 2u, true, HITEC_C_ACK, LINK_HITEC_DEC_ENTRY,
                 HITEC_C_ACK);
    SST(LINK_HT_W_SUPPLY_MV) = MV;
    SST(LINK_HT_W_SUPPLY_MA) = MA;
    SST(LINK_HT_W_OFF_MS) = 500u;
    return cmd(LINK_HITEC_OP_POWER, CH, KEY);
}

/* Passes until the POWER has ended: OPEN with its result in. */
static void power_done(void)
{
    for (unsigned i = 0; i < 20000u
                         && (state() != LINK_HITEC_OPEN
                             || result() == LINK_HITEC_RESULT_RUNNING);
         ++i) {
        tick();
    }
    CHECK_EQ(state(), LINK_HITEC_OPEN);
}

/* ===================================================================== cases */

TEST_CASE(the_entry_decoder_fits_a_classic_listen_or_power_only)
{
    hitec_xfer_t x;

    open_classic();
    /* A LISTEN with it: taken; nothing comes, SILENT. */
    stage_listen(5000u, 2u, true, HITEC_C_ACK, LINK_HITEC_DEC_ENTRY,
                 HITEC_C_ACK);
    CHECK_EQ(cmd(LINK_HITEC_OP_LISTEN, CH, KEY), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_NONE);
    settle();
    CHECK_EQ(rx_code(), HITEC_RX_ERR_SILENT);
    CHECK_EQ((reg(LINK_HT_CAP) >> 12) & 0x7u, LINK_HITEC_DEC_ENTRY);
    /* A SEND: refused. */
    hitec_c_xfer(HITEC_C_READ_EEPROM, 0x12u, 0u, &x);
    stage_send(&x, LINK_HITEC_DEC_ENTRY, HITEC_C_ACK);
    CHECK_EQ(cmd(LINK_HITEC_OP_SEND, CH, KEY), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_RANGE);
    /* A decoder past it, and bit 3. */
    stage_listen(5000u, 2u, false, 0u, LINK_HITEC_DEC_ENTRY + 1u,
                 HITEC_C_ACK);
    CHECK_EQ(cmd(LINK_HITEC_OP_LISTEN, CH, 0), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_RANGE);
    stage_listen(5000u, 2u, false, 0u, 0x08u | LINK_HITEC_DEC_LISTEN,
                 HITEC_C_ACK);
    CHECK_EQ(cmd(LINK_HITEC_OP_LISTEN, CH, 0), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_RANGE);
    CHECK_EQ(g_drv.starts, 1);
    /* A D series line: refused. */
    fresh();
    open_line(HITEC_D, HITEC_DRIVE_PUSH_PULL);
    stage_listen(5000u, 2u, false, 0u, LINK_HITEC_DEC_ENTRY, HITEC_C_ACK);
    CHECK_EQ(cmd(LINK_HITEC_OP_LISTEN, CH, 0), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_RANGE);
    CHECK_EQ(g_drv.starts, 0);
}

TEST_CASE(a_power_runs_the_classic_entry_on_the_iomcu)
{
    classic_servo(0u);
    CHECK_EQ(entry_power(HITEC_SES_C_JOINT_WINDOW_US), 0);
    CHECK_EQ(refusal(), LINK_HITEC_REF_NONE);
    power_done();
    CHECK_EQ(result(), LINK_HITEC_RESULT_DONE);
    CHECK_EQ(g_drv.x.max_rx, 2);
    CHECK_EQ(g_drv.x.answer, 1);
    CHECK_EQ(cap_n(), 2);
    CHECK_EQ(cap_byte(0), HITEC_C_ACK);
    CHECK_EQ(cap_byte(1), HITEC_C_ACK);
    CHECK((reg(LINK_HT_CAP) & LINK_HT_CAP_ANSWERED) != 0u);
    CHECK_EQ((reg(LINK_HT_CAP) >> 12) & 0x7u, LINK_HITEC_DEC_ENTRY);
    CHECK_EQ(rx_code(), HITEC_RX_OK);
    /* The spacing in ms: the model's 250ms. */
    CHECK_EQ(reg(LINK_HT_VALUE), HITEC_SIM_NEXT_US / 1000u);
    CHECK(!g_drv.next_pending);
}

TEST_CASE(the_page_takes_the_second_plus_from_125ms_to_1000ms)
{
    static const struct {
        uint32_t next_us;
        uint8_t rx;
        uint16_t value;
    } k[] = {
        { 124999u, HITEC_RX_ERR_EARLY, 0u },
        { 125000u, HITEC_RX_OK, 125u },
        { 267000u, HITEC_RX_OK, 267u },
        { 1000000u, HITEC_RX_OK, 1000u },
        { 1000001u, HITEC_RX_ERR_LATE, 0u },
    };

    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        classic_servo(k[i].next_us);
        CHECK_EQ(entry_power(HITEC_SES_C_JOINT_WINDOW_US), 0);
        power_done();
        CHECK_EQ(cap_n(), 2);
        CHECK_EQ(rx_code(), k[i].rx);
        CHECK_EQ(reg(LINK_HT_VALUE), k[i].value);
    }
}

TEST_CASE(the_second_plus_is_heard_within_the_window_only)
{
    /* The window counts the waiting: up to the first `+`, then from the
     * end of the answer to the second; one byte and the answer are 10 bit
     * times each. */
    const uint32_t frame_ns = hitec_bits_ns(HITEC_CLASSIC, 10u);
    const uint32_t at1_ns = 59000000u + HITEC_SIM_NEXT_US * 1000u;
    const uint32_t wait_ns = at1_ns - 2u * frame_ns;
    const uint32_t limit_us = (wait_ns + 999u) / 1000u;

    classic_servo(0u);
    CHECK_EQ(entry_power(limit_us), 0);
    power_done();
    CHECK_EQ(cap_n(), 2);
    CHECK_EQ(rx_code(), HITEC_RX_OK);
    /* 1us less: the second `+` comes after the window, a byte too few. */
    classic_servo(0u);
    CHECK_EQ(entry_power(limit_us - 1u), 0);
    power_done();
    CHECK_EQ(result(), LINK_HITEC_RESULT_DONE);
    CHECK_EQ(cap_n(), 1);
    CHECK_EQ(rx_code(), HITEC_RX_ERR_LENGTH);
}

TEST_CASE(a_stop_cuts_the_entry_listen)
{
    classic_servo(0u);
    CHECK_EQ(entry_power(HITEC_SES_C_JOINT_WINDOW_US), 0);
    /* Into the LISTEN: the OFF, its read, the 500ms and the ON. */
    for (unsigned i = 0; i < 2000u && state() != LINK_HITEC_BUSY; ++i) {
        tick();
    }
    CHECK_EQ(state(), LINK_HITEC_BUSY);
    hitec_port_step(&g_port, true, true, g_ms);
    power_done();
    CHECK_EQ(result(), LINK_HITEC_RESULT_CUT);
    CHECK(flag(LINK_HT_F_STOPPED));
    CHECK(rx_code() != HITEC_RX_OK);
}

int main(void)
{
    RUN(the_entry_decoder_fits_a_classic_listen_or_power_only);
    RUN(a_power_runs_the_classic_entry_on_the_iomcu);
    RUN(the_page_takes_the_second_plus_from_125ms_to_1000ms);
    RUN(the_second_plus_is_heard_within_the_window_only);
    RUN(a_stop_cuts_the_entry_listen);
    return test_summary("hitec_port_entry");
}
