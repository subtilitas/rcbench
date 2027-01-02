/**
 * @file
 * @brief The power node's INA228 search and shunt setting
 *         (firmware/node/main/sensor/node_pwr_sens.c), over the modelled bus of
 *         fake_ina.h.
 *
 * The failures this is about: a node that finds only the MATEK at 0x45
 * and not a board at 0x40 or 0x4F; a search that stalls the 1130µs tick
 * with more than two transactions, asks outside 0x40 to 0x4F (the display
 * board's touch controller at 0x38 and codec at 0x18) or counts its NACKs
 * as bus errors; a part of another maker, or a TI part of another die,
 * taken for the INA228 or written to; a shunt that does not scale CURRENT
 * and POWER by the datasheet's equations; a shunt out of range taken; a
 * fixed address that asks another address; a MATEK on the default shunt
 * whose set-up or windows differ by a byte from the shared driver set up
 * by hand at 0x45 with 200µΩ at its range's full scale; a range that
 * clips 500A on rpn2's 125µΩ; and a range that misses the rule at its
 * edge, 81µΩ and 82µΩ.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fake_ina.h"
#include "ina228.h"
#include "node_pwr_sens.h"
#include "rcnode.h"
#include "sense_bus.h"

static fake_bus_t  fb;
static sense_bus_t bus;
static psens_t     s;

/** The display board's other parts, outside the search's range. */
static fake_part_t *touch;
static fake_part_t *codec;

/** A bus with the display board's touch controller and codec on it. */
static void display_bus(void)
{
    fake_bus_init(&fb, &bus);
    touch = fake_add(&fb, FAKE_AS5600, 0x38u, 0.0);
    codec = fake_add(&fb, FAKE_AS5600, 0x18u, 0.0);
}

/** Every read and write a part has had. */
static unsigned touched(const fake_part_t *p)
{
    unsigned n = 0u;
    for (size_t i = 0; i < 256; ++i) {
        n += p->reads[i] + p->writes[i];
    }
    return n;
}

/** Writes a part has had. */
static unsigned writes_to(const fake_part_t *p)
{
    unsigned n = 0u;
    for (size_t i = 0; i < 256; ++i) {
        n += p->writes[i];
    }
    return n;
}

/**
 * Step until the part is online or @p max steps pass, each step 1ms on,
 * each search step at most two transactions.
 * @return The steps taken, max + 1 when the part did not come online.
 */
static unsigned step_online(uint32_t *now, unsigned max)
{
    for (unsigned i = 1u; i <= max; ++i) {
        const bool bound = s.bound;
        const unsigned before = fb.transactions;
        const bool on = psens_step(&s, *now);
        if (!bound) {
            CHECK(fb.transactions - before <= 2u);
        }
        *now += 1u;
        if (on) {
            return i;
        }
    }
    return max + 1u;
}

/* ------------------------------------------------------------ search */

TEST_CASE(an_ina228_at_0x40_is_found_at_the_first_address_and_probed_next)
{
    display_bus();
    fake_part_t *p = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    CHECK_EQ(psens_state(&s), SENSE_PART_UNPROBED);
    uint32_t now = 100u;
    CHECK_EQ(step_online(&now, 40u), 2u);
    CHECK_EQ(psens_addr(&s), 0x40u);
    CHECK_EQ(psens_state(&s), SENSE_PART_ONLINE);
    CHECK_EQ(p->reg[INA228_SHUNT_CAL], INA228_SHUNT_CAL_ADC);
    CHECK_EQ(p->reg[INA228_CONFIG], 0u);   /* 200µΩ: ADCRANGE 0 */
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

TEST_CASE(an_ina228_at_0x4f_is_found_after_15_nacks_one_address_a_step)
{
    display_bus();
    (void)fake_add(&fb, FAKE_INA228, 0x4Fu, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 0u;
    /* 15 addresses without an answer, a step each, then the find, then
     * the probe. */
    for (unsigned i = 0u; i < 15u; ++i) {
        const unsigned before = fb.transactions;
        CHECK(!psens_step(&s, now++));
        CHECK_EQ(fb.transactions - before, 1u);
        CHECK(!s.bound);
    }
    CHECK(!psens_step(&s, now++));
    CHECK(s.bound);
    CHECK_EQ(psens_addr(&s), 0x4Fu);
    CHECK(psens_step(&s, now++));
    /* A NACK is a missing address, not a bus error. */
    CHECK_EQ(bus.errors, 0u);
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

TEST_CASE(no_ina228_ends_the_search_absent_and_waits_a_second_for_the_next)
{
    display_bus();
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 5000u;
    for (unsigned i = 0u; i < 16u; ++i) {
        CHECK(!psens_step(&s, now++));
    }
    CHECK_EQ(fb.transactions, 16u);
    CHECK_EQ(psens_state(&s), SENSE_PART_ABSENT);
    CHECK_EQ(psens_addr(&s), 0u);
    CHECK_EQ(bus.errors, 0u);
    /* Nothing goes out until SENSE_RETRY_MS after the search's end. */
    const uint32_t end = now - 1u;
    for (; now < end + SENSE_RETRY_MS; now += 7u) {
        CHECK(!psens_step(&s, now));
    }
    CHECK_EQ(fb.transactions, 16u);
    CHECK(!psens_step(&s, end + SENSE_RETRY_MS));
    CHECK_EQ(fb.transactions, 17u);
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

TEST_CASE(a_part_of_another_maker_in_range_is_skipped_and_never_written)
{
    display_bus();
    fake_part_t *other = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    other->maker = 0x1234u;
    (void)fake_add(&fb, FAKE_INA228, 0x41u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 3u);
    CHECK_EQ(psens_addr(&s), 0x41u);
    CHECK_EQ(writes_to(other), 0u);
}

TEST_CASE(a_ti_part_of_another_die_alone_is_wrong_id_and_never_written)
{
    display_bus();
    fake_part_t *ina238 = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    ina238->device = 0x2381u;
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 16u), 17u);
    CHECK_EQ(psens_state(&s), SENSE_PART_WRONG_ID);
    CHECK_EQ(psens_addr(&s), 0u);
    CHECK_EQ(writes_to(ina238), 0u);
}

TEST_CASE(a_part_found_reset_is_searched_again_a_second_on_and_found_moved)
{
    display_bus();
    fake_part_t *p = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 2u);
    /* The part resets: the driver's read-back takes it offline.  Then the
     * board leaves and another comes at 0x4A. */
    fake_reset228(p);
    bool lost = false;
    CHECK_EQ(ina228_verify(&s.ina, &lost), SENSE_OK);
    CHECK(lost);
    p->present = false;
    (void)fake_add(&fb, FAKE_INA228, 0x4Au, 200e-6);
    CHECK(!psens_step(&s, now));
    CHECK_EQ(psens_state(&s), SENSE_PART_OFFLINE);
    const unsigned before = fb.transactions;
    CHECK(!psens_step(&s, now + SENSE_RETRY_MS - 1u));
    CHECK_EQ(fb.transactions, before);
    now += SENSE_RETRY_MS;
    CHECK(step_online(&now, 40u) <= 12u);
    CHECK_EQ(psens_addr(&s), 0x4Au);
}

TEST_CASE(a_stuck_bus_holds_the_search_on_its_address_until_the_recovery)
{
    display_bus();
    (void)fake_add(&fb, FAKE_INA228, 0x42u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    fb.low = true;
    CHECK(!psens_step(&s, 0u));
    CHECK(bus.stuck);
    const unsigned at_stuck = fb.transactions;
    CHECK(!psens_step(&s, 1u));
    CHECK_EQ(fb.transactions, at_stuck);
    CHECK_EQ(s.next, 0x40u);
    fb.low = false;
    sense_bus_recovered(&bus, 2u);
    uint32_t now = 3u;
    CHECK_EQ(step_online(&now, 40u), 4u);
    CHECK_EQ(psens_addr(&s), 0x42u);
}

/* ------------------------------------------------------------- shunt */

/** CURRENT_LSB in A by Equation 2 for SHUNT_CAL 4096 at @p adcrange. */
static double lsb_a(double shunt_ohm, uint8_t adcrange)
{
    return 4096.0 / (13107.2e6 * shunt_ohm * (adcrange != 0u ? 4.0 : 1.0));
}

/** A part on @p uohm with @p amps and @p volts, online through the search. */
static fake_part_t *online_on(uint16_t uohm, double amps, double volts)
{
    display_bus();
    fake_part_t *p = fake_add(&fb, FAKE_INA228, 0x40u, uohm * 1e-6);
    p->amps[0] = amps;
    p->volts[0] = volts;
    psens_init(&s, &bus, uohm);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 2u);
    return p;
}

TEST_CASE(the_shunt_scales_current_and_power_by_the_datasheet_equations)
{
    /* 12.3A on 10000µΩ: 123mV, inside the 163.84mV of ADCRANGE 0. */
    static const uint16_t shunts[] = { 50u, 200u, 500u, 1000u, 10000u };
    static const uint32_t fs_ma[] = { 819200u, 819200u, 327680u, 163840u,
                                      16384u };
    static const uint8_t range[] = { 1u, 0u, 0u, 0u, 0u };
    static const double amps[] = { 12.345, 12.345, 12.345, 12.345, 12.3 };
    for (size_t k = 0; k < 5u; ++k) {
        const uint16_t uohm = shunts[k];
        const double r = uohm * 1e-6;
        const fake_part_t *p = online_on(uohm, amps[k], 22.2);
        CHECK_EQ(psens_max_ma(uohm), fs_ma[k]);
        CHECK_EQ(s.cal.adcrange, range[k]);
        CHECK_EQ(p->reg[INA228_CONFIG],
                 range[k] != 0u ? INA228_CONFIG_ADCRANGE : 0u);
        CHECK_EQ(s.cal.shunt_cal, 4096u);
        CHECK_EQ(s.ina.cal.shunt_uohm, uohm);
        /* CURRENT (Equation 4) and POWER (Equation 5) from the codes. */
        const int32_t code = ina228_code20(
            (uint32_t)fake_value228(p, INA228_CURRENT));
        sense_value_t ua;
        CHECK_EQ(ina228_read_current(&s.ina, &ua), SENSE_OK);
        CHECK_NEAR((double)ua.value, code * lsb_a(r, range[k]) * 1e6, 1.0);
        CHECK_NEAR((double)ua.value, amps[k] * 1e6, lsb_a(r, range[k]) * 1e6);
        const uint32_t pcode = (uint32_t)fake_value228(p, INA228_POWER);
        uint64_t uw = 0u;
        CHECK_EQ(ina228_read_power(&s.ina, &uw), SENSE_OK);
        CHECK_NEAR((double)uw, pcode * 3.2 * lsb_a(r, range[k]) * 1e6, 1.0);
        CHECK_NEAR((double)uw, amps[k] * 22.2 * 1e6, 3.2 * lsb_a(r, range[k]) * 1e6);
    }
}

TEST_CASE(a_shunt_change_sets_the_part_up_again_and_rescales_the_same_code)
{
    fake_part_t *p = online_on(200u, 10.0, 12.0);
    sense_value_t before;
    CHECK_EQ(ina228_read_current(&s.ina, &before), SENSE_OK);
    CHECK(!psens_take_rearm(&s));
    const unsigned rstacc = p->writes[INA228_CONFIG];
    CHECK(psens_set_shunt(&s, 500u));
    CHECK(psens_step(&s, 100u));
    CHECK(psens_take_rearm(&s));
    CHECK(!psens_take_rearm(&s));
    /* The fake bus counts the writes behind psens_step(): cppcheck cannot
     * see that, so it takes the count as unchanged. */
    // cppcheck-suppress knownConditionTrueFalse
    CHECK(p->writes[INA228_CONFIG] > rstacc);   /* RSTACC and back */
    CHECK_EQ(psens_addr(&s), 0x40u);
    /* The same 10A drop read on a 500µΩ setting: 2/5 of it. */
    sense_value_t after;
    CHECK_EQ(ina228_read_current(&s.ina, &after), SENSE_OK);
    CHECK_NEAR((double)after.value, before.value * 200.0 / 500.0, 1.0);
}

/* The XT90 board as measured: 10.91V at the pack is 2.71V at VBUS, a discharge
 * of 3.8A reads negative.  Its values make both true, and the change sets the
 * part up again, so the accumulators begin anew. */
TEST_CASE(the_xt90_boards_factor_and_direction_make_true_values)
{
    fake_part_t *p = online_on(500u, -3.8, 2.707);
    sense_value_t ua;
    int32_t uv = 0;
    CHECK_EQ(ina228_read_current(&s.ina, &ua), SENSE_OK);
    CHECK_NEAR((double)ua.value, -3800000.0, 700.0);
    const unsigned set_ups = p->writes[INA228_CONFIG];
    CHECK(psens_set_front(&s, 4030u, true));
    CHECK(psens_step(&s, 100u));
    CHECK(psens_take_rearm(&s));
    // cppcheck-suppress knownConditionTrueFalse
    CHECK(p->writes[INA228_CONFIG] > set_ups);
    CHECK_EQ(ina228_read_current(&s.ina, &ua), SENSE_OK);
    CHECK_NEAR((double)ua.value, 3800000.0, 700.0);
    CHECK_EQ(ina228_read_vbus(&s.ina, &uv), SENSE_OK);
    CHECK_NEAR((double)uv, 10909000.0, 1000.0);
    /* The same values again change nothing; a bad factor is refused. */
    CHECK(psens_set_front(&s, 4030u, true));
    CHECK(psens_step(&s, 101u));
    CHECK(!psens_take_rearm(&s));
    CHECK(!psens_set_front(&s, 999u, false));
    CHECK(!psens_set_front(&s, 10001u, false));
    CHECK_EQ(s.front.factor_milli, 4030u);
    CHECK(s.front.reversed);
    /* A part found again keeps the board's values. */
    CHECK(psens_set_addr(&s, 0x40u));
    uint32_t now = 200u;
    CHECK(step_online(&now, 20u) <= 20u);
    CHECK_EQ(ina228_read_vbus(&s.ina, &uv), SENSE_OK);
    CHECK_NEAR((double)uv, 10909000.0, 1000.0);
}

/* The timer wake judges a pack by 5.0V at the pack: 1.24V at VBUS of the XT90
 * board.  Without a factor kept (a power-on) the voltage is VBUS's own. */
TEST_CASE(the_wake_check_reads_the_packs_voltage_by_the_kept_factor)
{
    /* VBUS: 195.3125µV a step in bits 23 to 4. */
    const uint32_t raw = (uint32_t)(1245000.0 / 195.3125) << 4;
    CHECK_NEAR((double)psens_wake_uv(raw, 4030u), 5017350.0, 1000.0);
    CHECK(psens_wake_uv(raw, 4030u) >= RCNODE_PACK_UV);
    CHECK_NEAR((double)psens_wake_uv(raw, 0u), 1245000.0, 200.0);
    CHECK_EQ(psens_wake_uv(raw, 1000u), psens_wake_uv(raw, 0u));
    CHECK_EQ(psens_wake_uv(raw, 10001u), psens_wake_uv(raw, 0u));
}

TEST_CASE(a_shunt_out_of_range_is_refused_and_changes_nothing)
{
    (void)online_on(200u, 1.0, 12.0);
    CHECK(!psens_set_shunt(&s, 49u));
    CHECK(!psens_set_shunt(&s, 10001u));
    CHECK(!psens_set_shunt(&s, 0u));
    CHECK_EQ(s.shunt_uohm, 200u);
    CHECK(!psens_take_rearm(&s));
    CHECK(psens_set_shunt(&s, 50u));
    CHECK(psens_set_shunt(&s, 10000u));
    CHECK_EQ(psens_max_ma(50u), 819200u);
    CHECK_EQ(psens_max_ma(10000u), 16384u);
    psens_init(&s, &bus, 7u);
    CHECK_EQ(s.shunt_uohm, RCNODE_SHUNT_DEF_UOHM);
}

/* ------------------------------------------------- the MATEK default */

/** Samples from a driver into windows, encoded, for 3 windows. */
static size_t frames_of(ina228_t *d, uint8_t *out, size_t cap)
{
    rcnode_win_t w;
    rcnode_win_init(&w);
    size_t n = 0u;
    for (uint64_t t = 0u; t < 3u * RCNODE_WIN_US + 2000u; t += 1130u) {
        rcnode_sample_t smp;
        memset(&smp, 0, sizeof smp);
        sense_value_t i;
        int32_t v = 0;
        if (ina228_read_current(d, &i) == SENSE_OK
            && ina228_read_vbus(d, &v) == SENSE_OK) {
            smp.ok = true;
            smp.clip = (int8_t)i.clip;
            smp.i_ua = i.value;
            smp.v_uv = v;
        }
        rcnode_pwr_win_t pw;
        if (rcnode_win_add(&w, t, &smp, RCNODE_WF_ONLINE, &pw)
            && n + RCNODE_PKT_MAX <= cap) {
            n += rcnode_enc_pwr_win(&pw, out + n, cap - n);
        }
    }
    return n;
}

TEST_CASE(the_matek_on_the_default_shunt_gives_byte_identical_frames)
{
    /* The shared driver set up by hand: 0x45, 200µΩ and 819,200mA, the full
     * scale of ADCRANGE 0 on it. */
    fake_bus_t fb_old;
    sense_bus_t bus_old;
    fake_bus_init(&fb_old, &bus_old);
    fake_part_t *old = fake_add(&fb_old, FAKE_INA228, 0x45u, 200e-6);
    old->amps[0] = 87.6;
    old->volts[0] = 24.1;
    ina228_t ref;
    CHECK_EQ(ina228_init(&ref, &bus_old, 0x45u, 200u, 819200u,
                         INA228_ADC_BENCH, NULL), INA228_SETUP_OK);
    CHECK_EQ(ref.cal.adcrange, 0u);
    CHECK(ina228_step(&ref, 0u));

    /* Now: the default from an empty store, the MATEK found at 0x45. */
    display_bus();
    fake_part_t *p = fake_add(&fb, FAKE_INA228, 0x45u, 200e-6);
    p->amps[0] = 87.6;
    p->volts[0] = 24.1;
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 7u);
    CHECK_EQ(psens_addr(&s), 0x45u);

    CHECK_EQ(s.ina.cal.shunt_uohm, ref.cal.shunt_uohm);
    CHECK_EQ(s.ina.cal.max_ma, ref.cal.max_ma);
    CHECK_EQ(s.ina.cal.shunt_cal, ref.cal.shunt_cal);
    CHECK_EQ(s.ina.cal.adcrange, ref.cal.adcrange);
    CHECK_EQ(s.ina.config, ref.config);
    CHECK_EQ(s.ina.adc_config, ref.adc_config);
    CHECK_EQ(memcmp(p->reg, old->reg, sizeof p->reg), 0);
    CHECK_EQ(memcmp(p->writes, old->writes, sizeof p->writes), 0);

    static uint8_t a[4u * RCNODE_PKT_MAX];
    static uint8_t b[4u * RCNODE_PKT_MAX];
    const size_t na = frames_of(&ref, a, sizeof a);
    const size_t nb = frames_of(&s.ina, b, sizeof b);
    CHECK(na >= 3u * RCNODE_PWR_WIN_LEN);
    CHECK_EQ(na, nb);
    CHECK_EQ(memcmp(a, b, na), 0);

    /* INFO's power part: 0x45, ADCRANGE 0, 200µΩ, as the set-up by hand;
     * the range INFO carries is the one the part runs at. */
    rcnode_info_t i_old;
    rcnode_info_t i_new;
    memset(&i_old, 0, sizeof i_old);
    i_old.proto = RCNODE_PROTO;
    i_old.role = RCNODE_ROLE_POWER;
    i_new = i_old;
    i_old.i228_addr = 0x45u;
    i_old.adcrange = ref.cal.adcrange;
    i_old.shunt_uohm = 200u;
    i_new.i228_addr = psens_addr(&s);
    i_new.adcrange = rcnode_adcrange(s.shunt_uohm);
    CHECK_EQ(i_new.adcrange, s.cal.adcrange);
    i_new.shunt_uohm = s.shunt_uohm;
    uint8_t ia[RCNODE_INFO_LEN];
    uint8_t ib[RCNODE_INFO_LEN];
    CHECK_EQ(rcnode_enc_info(&i_old, ia, sizeof ia), RCNODE_INFO_LEN);
    CHECK_EQ(rcnode_enc_info(&i_new, ib, sizeof ib), RCNODE_INFO_LEN);
    CHECK_EQ(memcmp(ia, ib, sizeof ia), 0);
}

/* ------------------------------------------------ 500A on rpn2's shunt */

/** The current of a part online on 125µΩ carrying @p amps. */
static sense_value_t on_125(double amps)
{
    (void)online_on(125u, amps, 44.4);
    sense_value_t i;
    CHECK_EQ(ina228_read_current(&s.ina, &i), SENSE_OK);
    return i;
}

TEST_CASE(rpn2s_125_uohm_reads_499_500_and_501_a_unclipped_at_adcrange_0)
{
    static const double amps[] = { 499.0, 500.0, 501.0 };
    for (size_t k = 0; k < 3u; ++k) {
        const sense_value_t i = on_125(amps[k]);
        CHECK_EQ(s.cal.adcrange, 0u);
        CHECK_EQ(psens_max_ma(125u), 1310720u);
        CHECK_EQ(i.clip, 0);
        /* Within one CURRENT step, 2.5mA on 125µΩ at ADCRANGE 0. */
        CHECK_NEAR((double)i.value, amps[k] * 1e6, 2500.0);
    }
    /* The ends: 1310A reads, past 1310.72A clips high. */
    sense_value_t i = on_125(1310.0);
    CHECK_EQ(i.clip, 0);
    i = on_125(1400.0);
    CHECK(i.clip > 0);
    i = on_125(-1400.0);
    CHECK(i.clip < 0);
}

TEST_CASE(adcrange_1_on_125_uohm_clips_500_a_at_327_68_a)
{
    /* A node built before the rule: ADCRANGE 1 on every shunt. */
    fake_bus_t f;
    sense_bus_t b;
    fake_bus_init(&f, &b);
    fake_part_t *p = fake_add(&f, FAKE_INA228, 0x40u, 125e-6);
    ina228_t d;
    CHECK_EQ(ina228_init(&d, &b, 0x40u, 125u, 327680u, INA228_ADC_BENCH, NULL),
             INA228_SETUP_OK);
    CHECK_EQ(d.cal.adcrange, 1u);
    CHECK(ina228_step(&d, 0u));
    static const double amps[] = { 499.0, 500.0, 501.0 };
    for (size_t k = 0; k < 3u; ++k) {
        p->amps[0] = amps[k];
        sense_value_t i;
        CHECK_EQ(ina228_read_current(&d, &i), SENSE_OK);
        /* A clipped sample carries no value: the window leaves it out
         * and the panel reads INFO's full scale, 327.68A. */
        CHECK(i.clip > 0);
    }
    p->amps[0] = 327.0;
    sense_value_t i;
    CHECK_EQ(ina228_read_current(&d, &i), SENSE_OK);
    CHECK_EQ(i.clip, 0);
}

TEST_CASE(the_rules_edge_81_uohm_runs_at_adcrange_1_and_82_uohm_at_0)
{
    const fake_part_t *p = online_on(81u, 400.0, 22.2);
    CHECK_EQ(s.cal.adcrange, 1u);
    CHECK_EQ(p->reg[INA228_CONFIG], INA228_CONFIG_ADCRANGE);
    CHECK_EQ(psens_max_ma(81u), 505679u);
    sense_value_t i;
    CHECK_EQ(ina228_read_current(&s.ina, &i), SENSE_OK);
    CHECK_EQ(i.clip, 0);
    CHECK_NEAR((double)i.value, 400.0e6, lsb_a(81e-6, 1u) * 1e6);
    p = online_on(82u, 1900.0, 22.2);
    CHECK_EQ(s.cal.adcrange, 0u);
    CHECK_EQ(p->reg[INA228_CONFIG], 0u);
    CHECK_EQ(psens_max_ma(82u), 1998048u);
    CHECK_EQ(ina228_read_current(&s.ina, &i), SENSE_OK);
    CHECK_EQ(i.clip, 0);
    CHECK_NEAR((double)i.value, 1900.0e6, lsb_a(82e-6, 0u) * 1e6);
    /* A change across the edge sets the part up at the other range. */
    CHECK(psens_set_shunt(&s, 81u));
    CHECK(psens_step(&s, 100u));
    CHECK_EQ(s.ina.cal.adcrange, 1u);
    CHECK_EQ(p->reg[INA228_CONFIG], INA228_CONFIG_ADCRANGE);
}

/* ------------------------------------------------------ the range choice */

TEST_CASE(each_range_choice_on_125_and_200_uohm_sets_the_part_up)
{
    static const uint16_t shunts[] = { 125u, 200u };
    /* AUTO, FINE, COARSE: ADCRANGE and full scale, mA. */
    static const uint8_t want_r[2][3] = { { 0u, 1u, 0u }, { 0u, 1u, 0u } };
    static const uint32_t want_fs[2][3] = {
        { 1310720u, 327680u, 1310720u }, { 819200u, 204800u, 819200u } };
    for (size_t k = 0; k < 2u; ++k) {
        const fake_part_t *p = online_on(shunts[k], 100.0, 22.2);
        for (uint8_t ch = 0u; ch <= RCNODE_RANGE_COARSE; ++ch) {
            const uint8_t was = s.cal.adcrange;
            CHECK(psens_set_range(&s, ch));
            CHECK(psens_step(&s, 100u + ch));
            /* A set-up again only when the ADCRANGE changed. */
            CHECK_EQ(psens_take_rearm(&s), was != want_r[k][ch]);
            CHECK_EQ(s.ina.cal.adcrange, want_r[k][ch]);
            CHECK_EQ(p->reg[INA228_CONFIG],
                     want_r[k][ch] != 0u ? INA228_CONFIG_ADCRANGE : 0u);
            CHECK_EQ(psens_full_ma(&s), want_fs[k][ch]);
            CHECK_EQ(rcnode_adcrange_for(ch, shunts[k]), want_r[k][ch]);
            sense_value_t i;
            CHECK_EQ(ina228_read_current(&s.ina, &i), SENSE_OK);
            CHECK_EQ(i.clip, 0);
            CHECK_NEAR((double)i.value, 100.0e6,
                       lsb_a(shunts[k] * 1e-6, want_r[k][ch]) * 1e6);
        }
        CHECK(!psens_set_range(&s, 3u));
        CHECK_EQ(s.range, RCNODE_RANGE_COARSE);
    }
}

TEST_CASE(fine_on_125_uohm_clips_500_a_and_keeps_the_matek_at_204_8_a)
{
    (void)online_on(125u, 500.0, 44.4);
    CHECK(psens_set_range(&s, RCNODE_RANGE_FINE));
    CHECK(psens_step(&s, 100u));
    sense_value_t i;
    CHECK_EQ(ina228_read_current(&s.ina, &i), SENSE_OK);
    CHECK(i.clip > 0);
    /* The MATEK at FINE: the driver set up by hand at 204,800mA, byte for
     * byte, as the node ran before the range rule. */
    fake_bus_t fb_old;
    sense_bus_t bus_old;
    fake_bus_init(&fb_old, &bus_old);
    fake_part_t *old = fake_add(&fb_old, FAKE_INA228, 0x40u, 200e-6);
    ina228_t ref;
    CHECK_EQ(ina228_init(&ref, &bus_old, 0x40u, 200u, 204800u,
                         INA228_ADC_BENCH, NULL), INA228_SETUP_OK);
    CHECK(ina228_step(&ref, 0u));
    const fake_part_t *p = online_on(200u, 87.6, 24.1);
    old->amps[0] = 87.6;
    old->volts[0] = 24.1;
    CHECK(psens_set_range(&s, RCNODE_RANGE_FINE));
    CHECK(psens_step(&s, 100u));
    CHECK_EQ(s.ina.cal.adcrange, ref.cal.adcrange);
    CHECK_EQ(s.ina.cal.max_ma, ref.cal.max_ma);
    CHECK_EQ(s.ina.config, ref.config);
    CHECK_EQ(p->reg[INA228_CONFIG], old->reg[INA228_CONFIG]);
    CHECK_EQ(p->reg[INA228_SHUNT_CAL], old->reg[INA228_SHUNT_CAL]);
    static uint8_t a[4u * RCNODE_PKT_MAX];
    static uint8_t b[4u * RCNODE_PKT_MAX];
    const size_t na = frames_of(&ref, a, sizeof a);
    const size_t nb = frames_of(&s.ina, b, sizeof b);
    CHECK_EQ(na, nb);
    CHECK_EQ(memcmp(a, b, na), 0);
}

TEST_CASE(the_wake_check_asks_one_address_and_takes_only_an_ina228)
{
    display_bus();
    fake_part_t *other = fake_add(&fb, FAKE_INA228, 0x43u, 200e-6);
    other->device = 0x2381u;
    (void)fake_add(&fb, FAKE_INA228, 0x4Eu, 200e-6);
    bool ti = false;
    CHECK(!psens_is_ina228(&bus, 0x40u, &ti));
    CHECK(!ti);
    CHECK(!psens_is_ina228(&bus, 0x43u, &ti));
    CHECK(ti);
    CHECK(psens_is_ina228(&bus, 0x4Eu, NULL));
    CHECK(!psens_is_ina228(&bus, 0x38u, NULL));
    CHECK(!psens_is_ina228(&bus, 0x18u, NULL));
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

/* Sleep's shutdown write: the part online, or the kept address only when
 * an INA228 still answers there; nothing for no part, another maker's
 * part or a TI part of another die at the kept address. */
TEST_CASE(sleep_writes_shutdown_only_to_an_ina228)
{
    display_bus();
    fake_part_t *ina = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    CHECK_EQ(psens_shut_down(&bus, 0u, 0x41u), 0u);       /* none there */
    CHECK_EQ(writes_to(ina), 0u);
    fake_part_t *pca = fake_add(&fb, FAKE_INA228, 0x41u, 200e-6);
    pca->maker = 0x1234u;                                  /* a PCA9685 */
    CHECK_EQ(psens_shut_down(&bus, 0u, 0x41u), 0u);
    CHECK_EQ(writes_to(pca), 0u);
    pca->maker = INA228_MAKER_ID;
    pca->device = 0x2381u;                                 /* an INA238 */
    CHECK_EQ(psens_shut_down(&bus, 0u, 0x41u), 0u);
    CHECK_EQ(writes_to(pca), 0u);
    CHECK_EQ(psens_shut_down(&bus, 0u, 0x40u), 0x40u);
    CHECK_EQ(ina->reg[INA228_ADC_CONFIG],
             ina228_adc_config(INA228_MODE_SHUTDOWN, 4, 4, 0, 0));
    CHECK_EQ(psens_shut_down(&bus, 0x40u, 0u), 0x40u);     /* online */
    CHECK_EQ(psens_shut_down(&bus, 0u, 0u), 0u);
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

TEST_CASE(a_fixed_address_asks_that_address_alone)
{
    display_bus();
    const fake_part_t *low = fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    (void)fake_add(&fb, FAKE_INA228, 0x45u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    CHECK(psens_set_addr(&s, 0x45u));
    CHECK(!psens_set_addr(&s, 0x45u));
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 2u);
    CHECK_EQ(psens_addr(&s), 0x45u);
    /* The part at 0x40, first in the AUTO search, was never asked. */
    CHECK_EQ(touched(low), 0u);
    CHECK_EQ(touched(touch), 0u);
    CHECK_EQ(touched(codec), 0u);
}

TEST_CASE(a_fixed_address_without_an_ina228_is_absent_and_back_to_auto_finds)
{
    display_bus();
    (void)fake_add(&fb, FAKE_INA228, 0x40u, 200e-6);
    psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
    (void)psens_set_addr(&s, 0x4Au);
    uint32_t now = 0u;
    const unsigned before = fb.transactions;
    CHECK(!psens_step(&s, now++));
    CHECK_EQ(fb.transactions - before, 1u);   /* one NACK */
    CHECK_EQ(psens_state(&s), SENSE_PART_ABSENT);
    CHECK_EQ(psens_addr(&s), 0u);
    /* The next search waits SENSE_RETRY_MS and asks 0x4A again only. */
    for (unsigned i = 0u; i < 50u; ++i) {
        CHECK(!psens_step(&s, now++));
    }
    CHECK_EQ(fb.transactions - before, 1u);
    /* AUTO (a setting out of range is AUTO) searches at once. */
    CHECK(psens_set_addr(&s, 0x77u));
    CHECK_EQ(s.fixed, 0u);
    CHECK(step_online(&now, 40u) <= 3u);
    CHECK_EQ(psens_addr(&s), 0x40u);
    /* A change ends the binding: the part is searched at the new one. */
    CHECK(psens_set_addr(&s, 0x4Au));
    CHECK(!s.bound);
    CHECK_EQ(psens_state(&s), SENSE_PART_UNPROBED);
}

/**
 * rpn2's bus: 8 TMP1075s at 0x48 to 0x4F, each answering a register it
 * does not have with @p any (what a TMP1075 answers there is not given).
 */
static void tmp1075_bus(fake_part_t *tmp[8], uint16_t any)
{
    display_bus();
    for (uint8_t k = 0u; k < 8u; ++k) {
        tmp[k] = fake_add(&fb, FAKE_TMP1075, (uint8_t)(0x48u + k), 0.0);
        tmp[k]->any = any;
        tmp[k]->reg[TMP1075_TEMP] = 0x1900u;   /* 25C */
    }
}

TEST_CASE(tmp1075s_at_0x48_to_0x4f_never_bind_and_are_never_written)
{
    /* Whatever a TMP1075 answers at 3Eh and 3Fh, even TI's maker ID, its
     * die is no INA228's: AUTO ends absent or wrong ID. */
    static const uint16_t k_any[] = { 0x0000u, 0xFFFFu, 0x7500u, 0x5449u,
                                      0x2281u };
    for (size_t i = 0; i < sizeof k_any / sizeof k_any[0]; ++i) {
        fake_part_t *tmp[8];
        tmp1075_bus(tmp, k_any[i]);
        psens_init(&s, &bus, RCNODE_SHUNT_DEF_UOHM);
        uint32_t now = 0u;
        CHECK_EQ(step_online(&now, 40u), 41u);
        CHECK_EQ(psens_addr(&s), 0u);
        CHECK(psens_state(&s) == SENSE_PART_ABSENT
              || psens_state(&s) == SENSE_PART_WRONG_ID);
        for (int k = 0; k < 8; ++k) {
            CHECK_EQ(writes_to(tmp[k]), 0u);
        }
    }
}

TEST_CASE(an_ina228_beside_the_tmp1075s_is_found_at_0x40_and_at_0x47)
{
    fake_part_t *tmp[8];
    tmp1075_bus(tmp, 0x5449u);
    (void)fake_add(&fb, FAKE_INA228, 0x40u, 125e-6);
    psens_init(&s, &bus, 125u);
    uint32_t now = 0u;
    CHECK_EQ(step_online(&now, 40u), 2u);
    CHECK_EQ(psens_addr(&s), 0x40u);
    for (int k = 0; k < 8; ++k) {
        CHECK_EQ(touched(tmp[k]), 0u);
    }
    tmp1075_bus(tmp, 0x5449u);
    (void)fake_add(&fb, FAKE_INA228, 0x47u, 125e-6);
    psens_init(&s, &bus, 125u);
    now = 0u;
    CHECK_EQ(step_online(&now, 40u), 9u);
    CHECK_EQ(psens_addr(&s), 0x47u);
    for (int k = 0; k < 8; ++k) {
        CHECK_EQ(touched(tmp[k]), 0u);
    }
}

/* A shunt of 500uOhm read as the default 200uOhm shows 2.5 times the current:
 * nothing of a window goes out that holds a sample from before the settings
 * were known, and no charge or energy. */
TEST_CASE(no_value_goes_out_before_the_shunt_and_the_address_are_known)
{
    const rcnode_pwr_win_t full = {
        .hdr = { .t_node = 20000u }, .n = 18u, .i_mean = 25000000,
        .i_max = 26000000, .v_mean = 11100u, .v_min = 11000u,
        .flags = RCNODE_WF_ONLINE | RCNODE_WF_RUN | RCNODE_WF_PACK
                 | RCNODE_WF_CLIP_HIGH,
    };
    psens_gate_t g = { 0 };
    rcnode_pwr_win_t w = full;
    psens_gate_win(&g, true, true, true, &w);
    CHECK(memcmp(&w, &full, sizeof w) == 0);
    /* One sample without them, the rest with: that window's values go. */
    psens_gate_win(&g, false, true, true, NULL);
    for (int k = 0; k < 17; ++k) {
        psens_gate_win(&g, true, true, true, NULL);
    }
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.flags, RCNODE_WF_RUN);
    CHECK_EQ(w.n, 0u);
    CHECK_EQ(w.i_mean, 0);
    CHECK_EQ(w.i_max, RCNODE_I_NONE);
    CHECK_EQ(w.v_mean, 0u);
    CHECK_EQ(w.v_min, RCNODE_V_NONE);
    CHECK_EQ(w.hdr.t_node, 20000u);
    uint8_t b[RCNODE_PKT_MAX];
    CHECK(rcnode_enc_pwr_win(&w, b, sizeof b) != 0u);
    /* The next window holds known samples alone. */
    w = full;
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.n, 18u);
    /* The sample that closes a window is the next one's: known at the close
     * says nothing for the window it opens. */
    psens_gate_win(&g, false, true, true, &w);
    CHECK_EQ(w.n, 18u);
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.n, 0u);

    /* The address names itself on each window that holds such a sample. */
    psens_gate_win(&g, true, false, true, &w);
    CHECK_EQ(w.flags, RCNODE_WF_RUN);
    for (int k = 0; k < 2; ++k) {
        w = full;
        psens_gate_win(&g, true, k == 0, true, k == 0 ? NULL : &w);
    }
    CHECK_EQ(w.flags, RCNODE_WF_RUN | RCNODE_WF_NO_ADDR);
    CHECK_EQ(w.n, 0u);
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.flags, RCNODE_WF_RUN | RCNODE_WF_NO_ADDR);
    w = full;
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.flags, full.flags);

    /* The front end names itself the same way. */
    psens_gate_win(&g, true, true, false, NULL);
    w = full;
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.flags, RCNODE_WF_RUN | RCNODE_WF_NO_FRONT);
    CHECK_EQ(w.n, 0u);
    w = full;
    psens_gate_win(&g, true, true, true, &w);
    CHECK_EQ(w.flags, full.flags);

    rcnode_pwr_acc_t a = { .flags = RCNODE_AF_ONLINE | RCNODE_AF_CHARGE_OK
                                    | RCNODE_AF_ENERGY_OK,
                           .charge = 7u, .energy = 9u, .epoch = 3u };
    psens_gate_win(&g, true, true, true, NULL);
    psens_gate_acc(&g, &a);
    CHECK_EQ(a.charge, 7u);
    /* The part's settings are those of the last sample: the shunt or the
     * address known before the next one changes nothing yet. */
    const rcnode_pwr_acc_t was = a;
    psens_gate_win(&g, true, false, true, NULL);
    psens_gate_acc(&g, &a);
    CHECK_EQ(a.flags, 0u);
    a = was;
    psens_gate_win(&g, false, true, true, NULL);
    psens_gate_acc(&g, &a);
    CHECK_EQ(a.flags, 0u);
    CHECK_EQ(a.charge, 0u);
    CHECK_EQ(a.energy, 0u);
    CHECK_EQ(a.epoch, 3u);
    a = was;
    psens_gate_win(&g, true, true, true, NULL);
    psens_gate_acc(&g, &a);
    CHECK_EQ(a.charge, 7u);

    static const uint8_t k_word[] = {
        [SENSE_PART_UNPROBED] = RCNODE_SENSOR_UNPROBED,
        [SENSE_PART_ABSENT] = RCNODE_SENSOR_ABSENT,
        [SENSE_PART_WRONG_ID] = RCNODE_SENSOR_WRONG_ID,
        [SENSE_PART_REFUSED] = RCNODE_SENSOR_REFUSED,
        [SENSE_PART_ONLINE] = RCNODE_SENSOR_ONLINE,
        [SENSE_PART_OFFLINE] = RCNODE_SENSOR_OFFLINE,
    };
    for (unsigned k = 0u; k < sizeof k_word; ++k) {
        CHECK_EQ(psens_status(true, (sense_state_t)k), k_word[k]);
        CHECK_EQ(psens_status(false, (sense_state_t)k), RCNODE_SENSOR_UNPROBED);
    }
    CHECK_EQ(psens_status(true, (sense_state_t)99), RCNODE_SENSOR_NONE);
}

int main(void)
{
    RUN(an_ina228_at_0x40_is_found_at_the_first_address_and_probed_next);
    RUN(an_ina228_at_0x4f_is_found_after_15_nacks_one_address_a_step);
    RUN(no_ina228_ends_the_search_absent_and_waits_a_second_for_the_next);
    RUN(a_part_of_another_maker_in_range_is_skipped_and_never_written);
    RUN(a_ti_part_of_another_die_alone_is_wrong_id_and_never_written);
    RUN(a_part_found_reset_is_searched_again_a_second_on_and_found_moved);
    RUN(a_stuck_bus_holds_the_search_on_its_address_until_the_recovery);
    RUN(the_shunt_scales_current_and_power_by_the_datasheet_equations);
    RUN(a_shunt_change_sets_the_part_up_again_and_rescales_the_same_code);
    RUN(the_xt90_boards_factor_and_direction_make_true_values);
    RUN(the_wake_check_reads_the_packs_voltage_by_the_kept_factor);
    RUN(a_shunt_out_of_range_is_refused_and_changes_nothing);
    RUN(the_matek_on_the_default_shunt_gives_byte_identical_frames);
    RUN(rpn2s_125_uohm_reads_499_500_and_501_a_unclipped_at_adcrange_0);
    RUN(adcrange_1_on_125_uohm_clips_500_a_at_327_68_a);
    RUN(the_rules_edge_81_uohm_runs_at_adcrange_1_and_82_uohm_at_0);
    RUN(each_range_choice_on_125_and_200_uohm_sets_the_part_up);
    RUN(fine_on_125_uohm_clips_500_a_and_keeps_the_matek_at_204_8_a);
    RUN(the_wake_check_asks_one_address_and_takes_only_an_ina228);
    RUN(sleep_writes_shutdown_only_to_an_ina228);
    RUN(a_fixed_address_asks_that_address_alone);
    RUN(a_fixed_address_without_an_ina228_is_absent_and_back_to_auto_finds);
    RUN(tmp1075s_at_0x48_to_0x4f_never_bind_and_are_never_written);
    RUN(an_ina228_beside_the_tmp1075s_is_found_at_0x40_and_at_0x47);
    RUN(no_value_goes_out_before_the_shunt_and_the_address_are_known);
    return test_summary("node_pwr_sens");
}
