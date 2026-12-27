/**
 * @file
 * @brief The TPS55285 target register model (protocols/tps55285), held to TI
 *         SLVSI72A sections 6.3 and 6.5 and section 7.
 *
 * The failures this is about: a host write that lands one register off
 * after an auto-increment, an undefined address that changes a register,
 * a reserved bit that reads back 1, a STATUS flag lost before the host
 * read it or kept after its cause is gone, a VREF taken from half a
 * write, and an EN low that leaves a register or a flag behind.  The
 * sequences are built from the transaction figures 6-9 to 6-12; expected
 * bytes are literals.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "tps55285_target.h"

/* ------------------------------------------------------------- helpers */

/** Write @p n bytes from register @p addr in one transaction, then STOP;
 *  returns how many of the address and data bytes were ACKed. */
static unsigned wr(tps55285_target_t *t, uint8_t addr, const uint8_t *b,
                   unsigned n)
{
    unsigned acks = 0u;
    if (!tps55285_target_start(t, false))
        return 0u;
    acks += tps55285_target_write(t, addr) ? 1u : 0u;
    for (unsigned i = 0; i < n; ++i)
        acks += tps55285_target_write(t, b[i]) ? 1u : 0u;
    tps55285_target_stop(t);
    return acks;
}

/** Write one register; true when both bytes were ACKed. */
static bool wr1(tps55285_target_t *t, uint8_t addr, uint8_t v)
{
    return wr(t, addr, &v, 1u) == 2u;
}

/** Read @p n bytes from register @p addr: address write, repeated START,
 *  reads, STOP (Figure 6-12). */
static void rd(tps55285_target_t *t, uint8_t addr, uint8_t *out, unsigned n)
{
    (void)tps55285_target_start(t, false);
    (void)tps55285_target_write(t, addr);
    (void)tps55285_target_start(t, true);
    for (unsigned i = 0; i < n; ++i)
        out[i] = tps55285_target_read(t);
    tps55285_target_stop(t);
}

/** Read one register over the bus. */
static uint8_t rd1(tps55285_target_t *t, uint8_t addr)
{
    uint8_t v = 0xEEu;
    rd(t, addr, &v, 1u);
    return v;
}

static const uint8_t k_reset[TPS55285_REG_COUNT] = {
    0xA4u, 0x01u, 0xE4u, 0x01u, 0x03u, 0xF0u, 0x20u, 0x01u,
};

/* --------------------------------------------------------------- cases */

TEST_CASE(a_power_on_start_reads_the_reset_values)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    for (uint8_t a = 0; a < TPS55285_REG_COUNT; ++a) {
        CHECK_EQ(tps55285_target_reg(&t, a), k_reset[a]);
        CHECK_EQ(rd1(&t, a), k_reset[a]);
    }
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK(!c.oe);
    CHECK(!tps55285_target_int(&t));
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_STATUS_READ);
    CHECK_EQ(tps55285_target_take(&t), 0u);
}

TEST_CASE(the_default_oe_strap_applies_at_power_on_only)
{
    tps55285_target_t t;
    tps55285_target_init(&t, true, TPS55285_START_POWER_ON);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0xA0u);
    CHECK_EQ(tps55285_target_reg(&t, 0x04u), 0x83u);

    /* Watchdog, brown-out or debugger start: OE and FB stay 0. */
    tps55285_target_init(&t, true, TPS55285_START_OTHER);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0x20u);
    CHECK_EQ(tps55285_target_reg(&t, 0x04u), 0x03u);
    CHECK_EQ(tps55285_target_take(&t), 0u);

    /* An EN cycle is a TPS55285 reset: the strap applies again. */
    tps55285_target_set_en(&t, false);
    tps55285_target_set_en(&t, true);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0xA0u);
    CHECK_EQ(tps55285_target_reg(&t, 0x04u), 0x83u);

    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0x20u);
}

TEST_CASE(a_single_byte_write_reads_back)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK(wr1(&t, 0x02u, 0x94u));
    CHECK_EQ(rd1(&t, 0x02u), 0x94u);
    CHECK(wr1(&t, 0x05u, 0x0Bu));
    CHECK_EQ(rd1(&t, 0x05u), 0x0Bu);
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.current_limit, 0x14u);
    CHECK(c.cdc_option);
    CHECK_EQ(c.cdc, 3u);
}

TEST_CASE(a_multi_byte_write_moves_the_address_on)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    const uint8_t b[] = { 0xBCu, 0x33u, 0x42u, 0x7Fu, 0xDEu };
    CHECK_EQ(wr(&t, 0x02u, b, 5u), 6u);
    uint8_t got[5];
    rd(&t, 0x02u, got, 5u);
    CHECK_EQ(got[0], 0xBCu);
    CHECK_EQ(got[1], 0x33u);
    CHECK_EQ(got[2], 0x42u);
    CHECK_EQ(got[3], 0x7Fu);
    CHECK_EQ(got[4], 0xDEu);
    CHECK_EQ(tps55285_target_take(&t),
             TPS55285_CHG_IOUT_LIMIT | TPS55285_CHG_VOUT_SR
                 | TPS55285_CHG_VOUT_FS | TPS55285_CHG_CDC
                 | TPS55285_CHG_MODE);
}

TEST_CASE(a_multi_byte_read_runs_across_status_into_undefined_addresses)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_target_set_faults(&t, TPS55285_STATUS_OVP);
    tps55285_target_set_faults(&t, 0u);
    uint8_t got[5];
    rd(&t, 0x05u, got, 5u);
    CHECK_EQ(got[0], 0xF0u);
    CHECK_EQ(got[1], 0x20u);
    CHECK_EQ(got[2], 0x21u); /* OVP latched, buck */
    CHECK_EQ(got[3], 0x00u); /* 08h */
    CHECK_EQ(got[4], 0x00u); /* 09h */
    /* The STATUS read inside the run cleared the flag. */
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x01u);
}

TEST_CASE(the_address_wraps_from_ffh_to_00h)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    uint8_t got[258];
    rd(&t, 0x00u, got, 258u);
    CHECK_EQ(got[0], 0xA4u);
    CHECK_EQ(got[7], 0x01u);
    CHECK_EQ(got[8], 0x00u);
    CHECK_EQ(got[255], 0x00u); /* FFh */
    CHECK_EQ(got[256], 0xA4u); /* 00h again */
    CHECK_EQ(got[257], 0x01u);
}

TEST_CASE(a_read_without_an_address_continues_where_the_last_one_ended)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    /* Nothing addressed since reset: the read starts at 00h. */
    CHECK(tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0xA4u);
    CHECK_EQ(tps55285_target_read(&t), 0x01u);
    tps55285_target_stop(&t);
    CHECK(tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0xE4u);
    tps55285_target_stop(&t);
    /* A write that sets the address only, then a read in a new
     * transaction. */
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x06u));
    tps55285_target_stop(&t);
    CHECK(tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0x20u);
    tps55285_target_stop(&t);
}

TEST_CASE(an_undefined_register_address_is_nacked_and_changes_nothing)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    static const uint8_t bad[] = { 0x08u, 0x10u, 0x7Fu, 0x80u, 0xFFu };
    for (unsigned i = 0; i < sizeof bad; ++i) {
        CHECK(tps55285_target_start(&t, false));
        CHECK(!tps55285_target_write(&t, bad[i]));
        /* Every byte up to the next START is ignored. */
        CHECK(!tps55285_target_write(&t, 0x00u));
        CHECK(!tps55285_target_write(&t, 0x80u));
        /* A repeated START read there returns 00h. */
        CHECK(tps55285_target_start(&t, true));
        CHECK_EQ(tps55285_target_read(&t), 0x00u);
        tps55285_target_stop(&t);
    }
    for (uint8_t a = 0; a < TPS55285_REG_COUNT; ++a)
        CHECK_EQ(tps55285_target_reg(&t, a), k_reset[a]);
    CHECK_EQ(tps55285_target_take(&t), 0u);
    /* The next transaction works. */
    CHECK(wr1(&t, 0x06u, 0x80u));
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0x80u);
}

TEST_CASE(a_write_run_past_mode_drops_status_and_undefined_bytes)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_target_set_faults(&t, TPS55285_STATUS_TSD);
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x06u));
    CHECK(tps55285_target_write(&t, 0x22u));  /* 06h */
    CHECK(tps55285_target_write(&t, 0x00u));  /* 07h: read only, ACKed */
    CHECK(!tps55285_target_write(&t, 0x55u)); /* 08h: dropped */
    CHECK(!tps55285_target_write(&t, 0x55u)); /* 09h: dropped */
    tps55285_target_stop(&t);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0x22u);
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x11u); /* flag kept */
    /* Writing STATUS directly changes nothing either. */
    CHECK(wr1(&t, 0x07u, 0x00u));
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x11u);
}

TEST_CASE(reserved_bits_keep_reading_zero)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    static const uint8_t want[TPS55285_CFG_REGS] = {
        0xFFu, 0x07u, 0xFFu, 0x33u, 0xC3u, 0xFFu, 0xFFu,
    };
    for (uint8_t a = 0; a < TPS55285_CFG_REGS; ++a) {
        CHECK(wr1(&t, a, 0xFFu));
        CHECK_EQ(rd1(&t, a), want[a]);
    }
    CHECK(wr1(&t, 0x03u, 0xCCu)); /* reserved bits only */
    CHECK_EQ(rd1(&t, 0x03u), 0x00u);
    CHECK(wr1(&t, 0x04u, 0x3Cu));
    CHECK_EQ(rd1(&t, 0x04u), 0x00u);
}

TEST_CASE(vref_commits_on_the_high_byte)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_cfg_t c;
    (void)tps55285_target_take(&t);

    /* 00h then 01h in one transaction: the 01h write commits. */
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x00u));
    CHECK(tps55285_target_write(&t, 0x80u));
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x1A4u);                         /* not yet */
    CHECK_EQ(tps55285_target_reg(&t, 0x00u), 0x80u);  /* image at once */
    CHECK_EQ(tps55285_target_take(&t), 0u);
    CHECK(tps55285_target_write(&t, 0x07u));
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x780u);
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_VREF);
    tps55285_target_stop(&t);
    CHECK_EQ(tps55285_target_take(&t), 0u);

    /* 01h alone commits with the low byte in the image. */
    CHECK(wr1(&t, 0x01u, 0x03u));
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x380u);
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_VREF);

    /* The same value again: no change. */
    CHECK(wr1(&t, 0x01u, 0x03u));
    CHECK_EQ(tps55285_target_take(&t), 0u);
}

TEST_CASE(a_low_byte_alone_commits_at_stop_not_at_repeated_start)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_cfg_t c;
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x00u));
    CHECK(tps55285_target_write(&t, 0x00u));
    /* A repeated START to read it back does not commit. */
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x00u));
    CHECK(tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0x00u);
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x1A4u);
    tps55285_target_stop(&t);
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x100u);
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_VREF);
    /* A STOP with nothing written commits nothing. */
    tps55285_target_stop(&t);
    CHECK_EQ(tps55285_target_take(&t), 0u);
}

TEST_CASE(a_change_flag_needs_a_new_value)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    for (uint8_t a = 2; a < TPS55285_CFG_REGS; ++a)
        CHECK(wr1(&t, a, k_reset[a]));
    CHECK_EQ(tps55285_target_take(&t), 0u);
    /* A change in reserved bits only is no change. */
    CHECK(wr1(&t, 0x03u, 0xC5u));
    CHECK_EQ(tps55285_target_take(&t), 0u);
    static const uint16_t flag[TPS55285_CFG_REGS] = {
        0u, 0u, TPS55285_CHG_IOUT_LIMIT, TPS55285_CHG_VOUT_SR,
        TPS55285_CHG_VOUT_FS, TPS55285_CHG_CDC, TPS55285_CHG_MODE,
    };
    for (uint8_t a = 2; a < TPS55285_CFG_REGS; ++a) {
        CHECK(wr1(&t, a, (uint8_t)(k_reset[a] ^ 0x01u)));
        CHECK_EQ(tps55285_target_take(&t), flag[a]);
    }
}

TEST_CASE(status_clears_on_read_and_sets_again_while_the_cause_lasts)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_target_set_faults(&t, TPS55285_STATUS_OCP);
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x41u);
    CHECK(tps55285_target_int(&t));
    /* Cause still present: read, and the flag is back at once. */
    CHECK_EQ(rd1(&t, 0x07u), 0x41u);
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x41u);
    CHECK(tps55285_target_int(&t));
    /* Cause gone: the flag stays until the next read. */
    tps55285_target_set_faults(&t, 0u);
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x41u);
    CHECK(tps55285_target_int(&t));
    (void)tps55285_target_take(&t);
    CHECK_EQ(rd1(&t, 0x07u), 0x41u);
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_STATUS_READ);
    CHECK_EQ(tps55285_target_reg(&t, 0x07u), 0x01u);
    CHECK(!tps55285_target_int(&t));
    CHECK_EQ(rd1(&t, 0x07u), 0x01u);
    /* A cause that came and went is read once. */
    tps55285_target_set_faults(&t, TPS55285_STATUS_SCP | TPS55285_STATUS_TSD
                                       | 0x0Fu);
    tps55285_target_set_faults(&t, 0u);
    CHECK_EQ(rd1(&t, 0x07u), 0x91u);
    CHECK_EQ(rd1(&t, 0x07u), 0x01u);
    /* Two causes, one ends: the read clears that one only. */
    tps55285_target_set_faults(&t, TPS55285_STATUS_OVP | TPS55285_STATUS_OCP);
    tps55285_target_set_faults(&t, TPS55285_STATUS_OVP);
    CHECK_EQ(rd1(&t, 0x07u), 0x61u);
    CHECK_EQ(rd1(&t, 0x07u), 0x21u);
}

TEST_CASE(the_indication_follows_the_masks_and_the_feedback_choice)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    static const uint8_t flag[4] = {
        TPS55285_STATUS_SCP, TPS55285_STATUS_OCP,
        TPS55285_STATUS_OVP, TPS55285_STATUS_TSD,
    };
    for (unsigned i = 0; i < 4u; ++i) {
        tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
        tps55285_target_set_faults(&t, flag[i]);
        CHECK(tps55285_target_int(&t));
        /* Its own mask bit off: no indication; the others do not matter. */
        CHECK(wr1(&t, 0x05u, (uint8_t)(0xF0u & ~flag[i])));
        CHECK(!tps55285_target_int(&t));
        CHECK(wr1(&t, 0x05u, flag[i]));
        CHECK(tps55285_target_int(&t));
        /* External feedback: FB/INT is the feedback input. */
        CHECK(wr1(&t, 0x04u, 0x80u));
        CHECK(!tps55285_target_int(&t));
        CHECK(wr1(&t, 0x04u, 0x00u));
        CHECK(tps55285_target_int(&t));
    }
}

TEST_CASE(status_reports_the_operating_mode)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_target_set_op(&t, TPS55285_OP_BOOST);
    CHECK_EQ(rd1(&t, 0x07u), 0x00u);
    tps55285_target_set_op(&t, TPS55285_OP_BUCK_BOOST);
    CHECK_EQ(rd1(&t, 0x07u), 0x02u);
    tps55285_target_set_faults(&t, TPS55285_STATUS_SCP);
    CHECK_EQ(rd1(&t, 0x07u), 0x82u);
    tps55285_target_set_op(&t, (tps55285_op_t)5); /* cut to 01b */
    CHECK_EQ(tps55285_target_reg(&t, 0x07u) & 0x03u, 0x01u);
}

TEST_CASE(en_low_resets_every_register_and_leaves_the_bus)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    const uint8_t b[] = { 0x80u, 0x07u, 0x94u, 0x13u, 0x41u, 0x0Fu, 0xDFu };
    CHECK_EQ(wr(&t, 0x00u, b, 7u), 8u);
    tps55285_target_set_faults(&t, TPS55285_STATUS_OCP);
    tps55285_target_set_op(&t, TPS55285_OP_BOOST);
    (void)tps55285_target_take(&t);

    tps55285_target_set_en(&t, false);
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_RESET);
    CHECK(!tps55285_target_start(&t, false));
    CHECK(!tps55285_target_write(&t, 0x06u));
    CHECK(!tps55285_target_write(&t, 0x80u));
    CHECK(!tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0xFFu);
    tps55285_target_stop(&t);
    CHECK(!tps55285_target_int(&t));
    for (uint8_t a = 0; a < TPS55285_REG_COUNT; ++a)
        CHECK_EQ(tps55285_target_reg(&t, a), k_reset[a]);
    /* EN low again: no second reset flag. */
    tps55285_target_set_en(&t, false);
    CHECK_EQ(tps55285_target_take(&t), 0u);

    tps55285_target_set_en(&t, true);
    CHECK_EQ(tps55285_target_take(&t), 0u);
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK(!c.oe);
    for (uint8_t a = 0; a < TPS55285_REG_COUNT; ++a)
        CHECK_EQ(rd1(&t, a), k_reset[a]);
    /* The cause still present sets its flag again. */
    tps55285_target_set_faults(&t, TPS55285_STATUS_OCP);
    CHECK_EQ(rd1(&t, 0x07u), 0x41u);
}

TEST_CASE(en_low_sets_the_register_address_back_to_00h)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK_EQ(rd1(&t, 0x06u), 0x20u); /* the address is 07h after this */
    tps55285_target_set_en(&t, false);
    tps55285_target_set_en(&t, true);
    /* A read with no address write since the reset starts at 00h. */
    CHECK(tps55285_target_start(&t, true));
    CHECK_EQ(tps55285_target_read(&t), 0xA4u);
    CHECK_EQ(tps55285_target_read(&t), 0x01u);
    tps55285_target_stop(&t);
}

TEST_CASE(en_low_in_the_middle_of_a_transaction_ends_it)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK(tps55285_target_start(&t, false));
    CHECK(tps55285_target_write(&t, 0x00u));
    CHECK(tps55285_target_write(&t, 0x00u));
    tps55285_target_set_en(&t, false);
    tps55285_target_set_en(&t, true);
    /* No START since: the bytes go nowhere and STOP commits nothing. */
    CHECK(!tps55285_target_write(&t, 0x55u));
    tps55285_target_stop(&t);
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK_EQ(tps55285_target_reg(&t, 0x00u), 0xA4u);
}

TEST_CASE(a_byte_out_of_place_is_refused)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    /* No START: neither a write nor a read. */
    CHECK(!tps55285_target_write(&t, 0x06u));
    CHECK_EQ(tps55285_target_read(&t), 0xFFu);
    /* A write byte inside a read. */
    CHECK(tps55285_target_start(&t, true));
    CHECK(!tps55285_target_write(&t, 0x06u));
    tps55285_target_stop(&t);
    /* A read clock inside a write. */
    CHECK(tps55285_target_start(&t, false));
    CHECK_EQ(tps55285_target_read(&t), 0xFFu);
    tps55285_target_stop(&t);
    /* After STOP. */
    CHECK(!tps55285_target_write(&t, 0x06u));
    for (uint8_t a = 0; a < TPS55285_REG_COUNT; ++a)
        CHECK_EQ(tps55285_target_reg(&t, a), k_reset[a]);
}

TEST_CASE(the_firmware_clears_oe_without_a_change_flag)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK(wr1(&t, 0x06u, 0xB0u));
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_MODE);
    tps55285_target_clear_oe(&t);
    CHECK_EQ(tps55285_target_reg(&t, 0x06u), 0x30u);
    CHECK_EQ(tps55285_target_take(&t), 0u);
    /* The host sets it again. */
    CHECK(wr1(&t, 0x06u, 0xB0u));
    CHECK_EQ(tps55285_target_take(&t), TPS55285_CHG_MODE);
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK(c.oe);
}

TEST_CASE(a_host_sequence_from_the_data_sheet)
{
    /* SLVSI72A: feedback ratio first, REF low byte then high byte before
     * OE (7.1), switching frequency before OE (6.3.7), then OE. */
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK(wr1(&t, 0x04u, 0x02u));     /* internal feedback, 0.0752 */
    CHECK(wr1(&t, 0x00u, 0x80u));
    CHECK(wr1(&t, 0x01u, 0x07u));     /* 0780h: 15V */
    CHECK(wr1(&t, 0x02u, 0xBCu));     /* 3A */
    CHECK(wr1(&t, 0x03u, 0x02u));     /* 128µs, 5mV/µs */
    CHECK(wr1(&t, 0x05u, 0xF0u));
    CHECK(wr1(&t, 0x06u, 0x24u));     /* hiccup, 800kHz, PFM, OE 0 */
    tps55285_cfg_t c;
    tps55285_target_cfg(&t, &c);
    CHECK(!c.oe);
    CHECK_EQ(tps55285_vout_uv(c.vref, c.intfb), 15011170u);
    CHECK_EQ(tps55285_ilim_ma(c.current_limit), 3000u);
    CHECK_EQ(tps55285_fsw_hz(c.fsw), 800000u);
    CHECK(wr1(&t, 0x06u, 0xA4u));     /* OE 1 */
    tps55285_target_cfg(&t, &c);
    CHECK(c.oe);
    CHECK_EQ(tps55285_target_take(&t),
             TPS55285_CHG_VREF | TPS55285_CHG_IOUT_LIMIT
                 | TPS55285_CHG_VOUT_SR | TPS55285_CHG_VOUT_FS
                 | TPS55285_CHG_MODE);
    /* The host polls STATUS, then EN drops: MODE reads OE 0 again. */
    CHECK_EQ(rd1(&t, 0x07u), 0x01u);
    tps55285_target_set_en(&t, false);
    tps55285_target_set_en(&t, true);
    CHECK_EQ(rd1(&t, 0x06u), 0x20u);
    CHECK_EQ(rd1(&t, 0x04u), 0x03u);
}

TEST_CASE(a_null_model_does_nothing)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    tps55285_target_init(NULL, true, TPS55285_START_POWER_ON);
    CHECK(!tps55285_target_start(NULL, false));
    CHECK(!tps55285_target_write(NULL, 0x00u));
    CHECK_EQ(tps55285_target_read(NULL), 0xFFu);
    tps55285_target_stop(NULL);
    tps55285_target_set_en(NULL, false);
    tps55285_target_set_faults(NULL, 0xF0u);
    tps55285_target_set_op(NULL, TPS55285_OP_BOOST);
    tps55285_target_clear_oe(NULL);
    CHECK_EQ(tps55285_target_reg(NULL, 0x00u), 0u);
    tps55285_target_cfg(NULL, &c);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK(!tps55285_target_int(NULL));
    CHECK_EQ(tps55285_target_take(NULL), 0u);

    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    tps55285_target_cfg(&t, NULL);
    CHECK_EQ(tps55285_target_reg(&t, 0x08u), 0u);
}

TEST_CASE(host_writes_clearing_oe_are_counted)
{
    tps55285_target_t t;
    tps55285_target_init(&t, false, TPS55285_START_POWER_ON);
    CHECK_EQ(t.oe_offs, 0u);
    CHECK(wr1(&t, TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE));
    CHECK(wr1(&t, TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE));
    CHECK_EQ(t.oe_offs, 0u);
    CHECK(wr1(&t, TPS55285_REG_MODE, TPS55285_RESET_MODE));
    CHECK(wr1(&t, TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE));
    CHECK_EQ(t.oe_offs, 1u);
    /* the firmware's own clear and an EN reset are not host writes */
    tps55285_target_clear_oe(&t);
    tps55285_target_set_en(&t, false);
    tps55285_target_set_en(&t, true);
    CHECK_EQ(t.oe_offs, 1u);
}

int main(void)
{
    RUN(a_power_on_start_reads_the_reset_values);
    RUN(host_writes_clearing_oe_are_counted);
    RUN(the_default_oe_strap_applies_at_power_on_only);
    RUN(a_single_byte_write_reads_back);
    RUN(a_multi_byte_write_moves_the_address_on);
    RUN(a_multi_byte_read_runs_across_status_into_undefined_addresses);
    RUN(the_address_wraps_from_ffh_to_00h);
    RUN(a_read_without_an_address_continues_where_the_last_one_ended);
    RUN(an_undefined_register_address_is_nacked_and_changes_nothing);
    RUN(a_write_run_past_mode_drops_status_and_undefined_bytes);
    RUN(reserved_bits_keep_reading_zero);
    RUN(vref_commits_on_the_high_byte);
    RUN(a_low_byte_alone_commits_at_stop_not_at_repeated_start);
    RUN(a_change_flag_needs_a_new_value);
    RUN(status_clears_on_read_and_sets_again_while_the_cause_lasts);
    RUN(the_indication_follows_the_masks_and_the_feedback_choice);
    RUN(status_reports_the_operating_mode);
    RUN(en_low_resets_every_register_and_leaves_the_bus);
    RUN(en_low_sets_the_register_address_back_to_00h);
    RUN(en_low_in_the_middle_of_a_transaction_ends_it);
    RUN(a_byte_out_of_place_is_refused);
    RUN(the_firmware_clears_oe_without_a_change_flag);
    RUN(a_host_sequence_from_the_data_sheet);
    RUN(a_null_model_does_nothing);
    return test_summary("tps55285_target");
}
