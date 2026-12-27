/**
 * @file
 * @brief Binding a protocol to pins, and the OUTPUTS page that falls out of it.
 *
 * The failures under test are the ones an operator cannot see: a pin that is
 * offered and then silently refused at the far end, a protocol change that
 * leaves more pins selected than it can drive, and a page written from a new
 * selection that still carries a slot from the last one.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "out_bind.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "outputs_pages.h"

#define BOARD ((uint16_t)OUTBIND_BOARD_PICO_HEADER)

static uint8_t idx(uint8_t gpio) { return outbind_index_of(BOARD, gpio); }

/* Every binding in this file is for the one board this build knows. */
static void init(outbind_t *b)
{
    outbind_init(b);
    outbind_set_board(b, BOARD);
}

static uint8_t proto_named(const char *name)
{
    const outbind_proto_t *p = outbind_protos();
    for (uint8_t i = 0; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(p[i].name, name) == 0) {
            return i;
        }
    }
    return 0u;
}

/* ------------------------------------------------------------- catalogue */

TEST_CASE(the_catalogue_is_the_header_and_nothing_else)
{
    const outbind_pin_t *p = outbind_pins(BOARD);
    /* GP23 to GP25 exist in the part and not on the pads, so they cannot be
     * wired and are not offered. */
    CHECK_EQ(idx(23), outbind_pin_count(BOARD));
    CHECK_EQ(idx(24), outbind_pin_count(BOARD));
    CHECK_EQ(idx(25), outbind_pin_count(BOARD));
    CHECK_EQ(idx(29), outbind_pin_count(BOARD));
    CHECK(idx(0) < outbind_pin_count(BOARD));
    CHECK(idx(28) < outbind_pin_count(BOARD));

    /*
     * In GPIO order, so a list drawn from it reads the way a pinout does.
     *
     * Bounded by this board's own count, not by OUTBIND_PINS.  The two are
     * equal today, which is the only reason the maximum worked here -- and it
     * would read past the catalogue the first time a board had fewer pins.
     */
    for (uint8_t i = 1; i < outbind_pin_count(BOARD); ++i) {
        if (p[i].gpio <= p[i-1].gpio) {
            T_FAIL("entry %u (GP%u) does not follow GP%u",
                   i, p[i].gpio, p[i-1].gpio);
        }
    }
}

TEST_CASE(the_reserved_set_holds_every_pin_the_header_does_not_offer)
{
    const uint64_t m = outbind_reserved_mask(BOARD);
    /* The catalogue's reserved six. */
    uint64_t want = (1ull << 3) | (1ull << 8) | (1ull << 9)
                  | (1ull << 10) | (1ull << 11) | (1ull << 12);
    /* The pins the module uses and does not bring out: the power
     * converter's MODE pin, the VBUS sense, LED1 and the VSYS sense. */
    want |= (1ull << 23) | (1ull << 24) | (1ull << 25) | (1ull << 29);
    /* Every number the RP2350A does not have, up to the page's last. */
    for (unsigned g = 30u; g <= OUT_MAX_PIN; ++g) {
        want |= 1ull << g;
    }
    /* Pinned exactly: the IOmcu hands this to outputs_reserve_pins(),
     * so a pin that quietly leaves this set becomes an output on the
     * heartbeat line, the CAN bus or the power converter. */
    CHECK_EQ(m, want);

    const outbind_pin_t *p = outbind_pins(BOARD);
    for (uint8_t i = 0; i < outbind_pin_count(BOARD); ++i) {
        const bool in = (m & (1ull << p[i].gpio)) != 0u;
        CHECK_EQ(in, p[i].reserved);
        /* A reserved pin says what has it, so the screen can too. */
        CHECK(!p[i].reserved || p[i].held_by != NULL);
    }
}

/* The kind stands beside the name on every board: a held pin has one, a free
 * pin has none, and the kind is the one its name says. */
TEST_CASE(every_held_pin_of_every_board_has_its_kind_of_holder)
{
    static const uint16_t boards[] = {
        OUTBIND_BOARD_PICO_HEADER, OUTBIND_BOARD_RBMOD, OUTBIND_BOARD_RSN,
        OUTBIND_BOARD_RSN9,
    };
    for (size_t b = 0; b < sizeof(boards) / sizeof(boards[0]); ++b) {
        const outbind_board_t *bd = outbind_board(boards[b]);
        CHECK(bd != NULL);
        for (uint8_t i = 0; bd != NULL && i < bd->count; ++i) {
            const outbind_pin_t *p = &bd->pins[i];
            const outbind_holder_t want =
                !p->reserved                             ? OUTBIND_HOLD_NONE
                : strcmp(p->held_by, "heartbeat") == 0   ? OUTBIND_HOLD_HEARTBEAT
                : strncmp(p->held_by, "CAN ", 4u) == 0   ? OUTBIND_HOLD_CAN
                                                         : OUTBIND_HOLD_NAMED;
            if (p->holder != (uint8_t)want) {
                T_FAIL("board %u GPIO %u: kind %u, not %u", boards[b],
                       p->gpio, p->holder, (unsigned)want);
            }
        }
    }
}

TEST_CASE(an_output_is_refused_on_each_pin_the_module_keeps_or_lacks)
{
    outputs_t o;
    outputs_init(&o, 0u);
    outputs_reserve_pins(&o, outbind_reserved_mask(BOARD));

    for (unsigned g = 0u; g <= OUT_MAX_PIN; ++g) {
        const uint8_t i = idx((uint8_t)g);
        const bool free = i < outbind_pin_count(BOARD)
                          && !outbind_pins(BOARD)[i].reserved;
        CHECK_EQ(outputs_pin_available(&o, (uint8_t)g), free);

        /* The bank's own door, not only the predicate. */
        const out_slot_t cfg = { .driver = OUT_DRIVER_PWM, .first_channel = 0,
                                 .channels = 1, .pin = (uint8_t)g,
                                 .rate_hz = 50 };
        CHECK_EQ(outputs_configure(&o, 0, &cfg), free);
        const out_slot_t none = { 0 };
        CHECK(outputs_configure(&o, 0, &none));
    }
    /* The ones the finding names, and some that stay free. */
    static const uint8_t refused[] = { 23, 24, 25, 29, 30, 31, 47, 48, 63 };
    for (unsigned k = 0; k < sizeof(refused); ++k) {
        CHECK(!outputs_pin_available(&o, refused[k]));
    }
    static const uint8_t bound[] = { 0, 1, 2, 4, 7, 13, 22, 26, 27, 28 };
    for (unsigned k = 0; k < sizeof(bound); ++k) {
        CHECK(outputs_pin_available(&o, bound[k]));
    }
}

TEST_CASE(the_pad_numbers_match_the_ones_printed_on_the_board)
{
    /* The four corners of the header, which the silkscreen names. */
    CHECK_EQ(outbind_pins(BOARD)[idx(0)].pad, 1);
    CHECK_EQ(outbind_pins(BOARD)[idx(15)].pad, 20);
    CHECK_EQ(outbind_pins(BOARD)[idx(16)].pad, 21);
    CHECK_EQ(outbind_pins(BOARD)[idx(3)].pad, 5);
}

/* ------------------------------------------------------------- selecting */

TEST_CASE(a_reserved_pin_cannot_be_chosen)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));

    CHECK(!outbind_can_add(&b, idx(3)));
    CHECK(!outbind_toggle(&b, idx(3)));
    CHECK(!outbind_toggle(&b, idx(10)));
    CHECK_EQ(outbind_chosen(&b), 0);

    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_chosen(&b), 1);
}

TEST_CASE(nothing_can_be_chosen_while_the_protocol_is_off)
{
    outbind_t b;
    init(&b);
    CHECK(!outbind_can_add(&b, idx(0)));
    CHECK(!outbind_toggle(&b, idx(0)));
}

TEST_CASE(a_pin_can_always_be_taken_back)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(0)));
    /* PPM is full at one pin, but undoing the one that filled it must work
     * or the operator is stuck with the choice they just made. */
    CHECK(!outbind_can_add(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_chosen(&b), 0);
}

TEST_CASE(ppm_takes_one_pin_and_pwm_takes_the_bank)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    static const uint8_t gp[9] = { 0,1,2,4,5,6,7,13,14 };
    for (unsigned i = 0; i < 8u; ++i) {
        CHECK(outbind_toggle(&b, idx(gp[i])));
    }
    CHECK_EQ(outbind_chosen(&b), 8);
    /* Eight slots is the whole bank; a ninth has nowhere to go. */
    CHECK(!outbind_toggle(&b, idx(gp[8])));

    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(!outbind_toggle(&b, idx(1)));
    CHECK_EQ(outbind_chosen(&b), 1);
}

/*
 * GP0 and GP16 are one compare register on two pads, as are GP1/17, GP2/18,
 * GP4/20, GP5/21 and GP6/22 on this header.  The IOmcu's
 * out_pwm_bind() refuses the second pin of a pair, so a PWM protocol is not
 * offered it beside a pin bound as PWM in either PWM protocol.  DShot runs
 * on PIO and is offered it; the other channel of the slice is a register of
 * its own and is offered too.
 */
TEST_CASE(a_pwm_pin_on_a_bound_pins_compare_register_is_not_offered)
{
    static const uint8_t pair[6][2] = {
        { 0, 16 }, { 1, 17 }, { 2, 18 }, { 4, 20 }, { 5, 21 }, { 6, 22 },
    };
    static const char *const pwm[2] = { "SERVO PWM", "MOTOR PWM" };
    for (unsigned p = 0; p < 6u; ++p) {
        for (unsigned o = 0; o < 2u; ++o) {
            const uint8_t a = pair[p][o], z = pair[p][1u - o];
            for (unsigned h = 0; h < 2u; ++h) {
                for (unsigned e = 0; e < 2u; ++e) {
                    outbind_t b;
                    init(&b);
                    outbind_set_proto(&b, proto_named(pwm[h]));
                    CHECK(outbind_toggle(&b, idx(a)));
                    outbind_set_proto(&b, proto_named(pwm[e]));
                    if (outbind_can_add(&b, idx(z))
                        || outbind_toggle(&b, idx(z))) {
                        T_FAIL("%s offered GP%u beside GP%u in %s", pwm[e],
                               z, a, pwm[h]);
                    }
                    CHECK(outbind_can_add(&b, idx((uint8_t)(a ^ 1u)))
                          || (a ^ 1u) == 3u || (a ^ 1u) == 23u);
                    outbind_set_proto(&b, proto_named("DSHOT300"));
                    CHECK(outbind_can_add(&b, idx(z)));
                }
            }
        }
    }
}

/*
 * The two refusals as the screens ask for them.  The slice rule needs the
 * programming port's pin: GP28 is slice 6 with GP13, and the IOmcu's
 * prog_port_slots_check() refuses it to PWM while the port holds GP13.  A
 * slot on GP13 leaves the port without a pin, and the slice is free then.
 */
TEST_CASE(the_pwm_clash_names_the_rule_and_the_pin)
{
    outbind_t b;
    uint8_t with = 0u;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));

    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 13u, &with),
             OUTBIND_CLASH_PROG_SLICE);
    CHECK_EQ(with, 13u);
    /* The port's own pin is the port's, not a clash; nor is a pin of
     * another slice, a reserved pin, or a port with no pin. */
    CHECK_EQ(outbind_pwm_clash(&b, idx(13), 13u, &with), OUTBIND_CLASH_NONE);
    CHECK_EQ(with, OUTBIND_NO_GPIO);
    CHECK_EQ(outbind_pwm_clash(&b, idx(14), 13u, NULL), OUTBIND_CLASH_NONE);
    CHECK_EQ(outbind_pwm_clash(&b, idx(12), 13u, NULL), OUTBIND_CLASH_NONE);
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), OUTBIND_NO_GPIO, NULL),
             OUTBIND_CLASH_NONE);
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), (uint8_t)(OUT_MAX_PIN + 1u),
                               NULL),
             OUTBIND_CLASH_NONE);
    /* A port on a pin this header does not bring out still has a slice:
     * GP29 is slice 6 too. */
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 29u, NULL),
             OUTBIND_CLASH_PROG_SLICE);
    /* MOTOR PWM is the same generator; DShot and PPM are not. */
    outbind_set_proto(&b, proto_named("MOTOR PWM"));
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 13u, NULL),
             OUTBIND_CLASH_PROG_SLICE);
    outbind_set_proto(&b, proto_named("DSHOT600"));
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 13u, NULL), OUTBIND_CLASH_NONE);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 13u, NULL), OUTBIND_CLASH_NONE);

    /* A slot on the port's pin: the port has none, and GP28 is free. */
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(13)));
    CHECK_EQ(outbind_pwm_clash(&b, idx(28), 13u, NULL), OUTBIND_CLASH_NONE);
    CHECK(outbind_toggle(&b, idx(13)));

    /* The compare register, with the bound pin named; the slice rule comes
     * first when both hold. */
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_pwm_clash(&b, idx(16), OUTBIND_NO_GPIO, &with),
             OUTBIND_CLASH_COMPARE);
    CHECK_EQ(with, 0u);
    CHECK_EQ(outbind_pwm_clash(&b, idx(16), 1u, &with),
             OUTBIND_CLASH_PROG_SLICE);
    CHECK_EQ(with, 1u);
    /* A pin a protocol holds is not refused: it can be given back. */
    CHECK_EQ(outbind_pwm_clash(&b, idx(0), OUTBIND_NO_GPIO, NULL),
             OUTBIND_CLASH_NONE);

    /* Nothing to ask about. */
    CHECK_EQ(outbind_pwm_clash(NULL, 0u, 13u, &with), OUTBIND_CLASH_NONE);
    CHECK_EQ(with, OUTBIND_NO_GPIO);
    CHECK_EQ(outbind_pwm_clash(&b, (uint8_t)OUTBIND_PINS, 13u, NULL),
             OUTBIND_CLASH_NONE);
    outbind_t none;
    outbind_init(&none);
    none.proto = 1u;
    CHECK_EQ(outbind_pwm_clash(&none, 0u, 1u, NULL), OUTBIND_CLASH_NONE);
    b.proto = (uint8_t)OUTBIND_PROTOS;
    CHECK_EQ(outbind_pwm_clash(&b, idx(16), OUTBIND_NO_GPIO, NULL),
             OUTBIND_CLASH_NONE);
}

TEST_CASE(switching_protocol_changes_which_set_is_edited)
{
    outbind_t b;
    init(&b);
    const uint8_t pwm = proto_named("SERVO PWM");
    const uint8_t dshot = proto_named("DSHOT600");

    outbind_set_proto(&b, pwm);
    for (uint8_t g = 0; g < 3u; ++g) {
        CHECK(outbind_toggle(&b, idx(g)));      /* GP0, GP1, GP2 */
    }
    CHECK_EQ(outbind_chosen(&b), 3);

    /*
     * The servo pins stay bound.  Binding a second protocol is not a way of
     * unbinding the first, so the set arrived at starts as it was left --
     * empty -- and the one left behind is still there to come back to.
     */
    outbind_set_proto(&b, dshot);
    CHECK_EQ(outbind_chosen(&b), 0);
    CHECK_EQ(outbind_chosen_total(&b), 3);
    for (uint8_t g = 0; g < 3u; ++g) {
        CHECK_EQ(outbind_group_of(&b, idx(g)), pwm);
    }

    /* A pin another protocol holds is that protocol's to give up: it is
     * refused here rather than taken away from it. */
    CHECK(!outbind_can_add(&b, idx(0)));
    CHECK(!outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_group_of(&b, idx(0)), pwm);

    CHECK(outbind_toggle(&b, idx(4)));
    CHECK_EQ(outbind_chosen(&b), 1);
    CHECK_EQ(outbind_chosen_total(&b), 4);

    outbind_set_proto(&b, pwm);
    CHECK_EQ(outbind_chosen(&b), 3);            /* as they were left */
    CHECK_EQ(outbind_group_of(&b, idx(4)), dshot);
}

TEST_CASE(the_slots_and_the_channels_are_one_budget_for_every_protocol)
{
    /*
     * Eight slots and eight channels on the page, shared.  PPM renders all
     * eight channels on its single pin, so a bench with PPM on it has room
     * for nothing else -- and that is a refusal to add, not a pin quietly
     * dropped from a page that would not have driven it.
     */
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_channels_used(&b), LINK_OUT_CHANNELS);

    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(!outbind_can_add(&b, idx(1)));
    CHECK(!outbind_toggle(&b, idx(1)));
    CHECK_EQ(outbind_chosen_total(&b), 1);

    /* With the PPM pin given back, the same pin is free again. */
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(1)));

    /* Eight single-channel pins fill both budgets at once. */
    static const uint8_t gp[7] = { 0, 2, 4, 5, 6, 7, 13 };
    for (unsigned i = 0; i < sizeof(gp) / sizeof(gp[0]); ++i) {
        CHECK(outbind_toggle(&b, idx(gp[i])));
    }
    CHECK_EQ(outbind_chosen_total(&b), LINK_OUT_SLOTS);
    CHECK_EQ(outbind_channels_used(&b), LINK_OUT_CHANNELS);
    CHECK(!outbind_can_add(&b, idx(14)));
}

/* ---------------------------------------------------------------- pages */

static uint16_t slot_reg(const uint16_t *regs, uint8_t slot, uint8_t field)
{
    return regs[(size_t)slot * LINK_OS_STRIDE + field];
}

TEST_CASE(each_pin_becomes_one_slot_in_pin_order)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    /* Ticked out of order; the page is written in pin order regardless, so
     * the lowest pin is channel 0 whatever order the screen was touched. */
    CHECK(outbind_toggle(&b, idx(13)));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(outbind_toggle(&b, idx(5)));

    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 3);
    static const uint8_t want[3] = { 0, 5, 13 };
    for (uint8_t s = 0; s < 3u; ++s) {
        CHECK_EQ(slot_reg(regs, s, LINK_OS_DRIVER), LINK_DRIVER_PWM);
        CHECK_EQ(slot_reg(regs, s, LINK_OS_PIN), want[s]);
        CHECK_EQ(slot_reg(regs, s, LINK_OS_RATE_HZ), 50);
        CHECK_EQ(LINK_OS_FIRST(slot_reg(regs, s, LINK_OS_RANGE)), s);
        CHECK_EQ(LINK_OS_CHANNELS(slot_reg(regs, s, LINK_OS_RANGE)), 1);
    }
    /* And every slot the selection did not use says so. */
    for (uint8_t s = 3; s < LINK_OUT_SLOTS; ++s) {
        CHECK_EQ(slot_reg(regs, s, LINK_OS_DRIVER), LINK_DRIVER_NONE);
    }
}

TEST_CASE(a_page_written_from_a_selection_carries_nothing_from_the_last_one)
{
    outbind_t b;
    uint16_t regs[LINK_OS_COUNT];

    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    for (uint8_t g = 0; g < 3u; ++g) { (void)outbind_toggle(&b, idx(g)); }
    CHECK_EQ(outbind_to_slots(&b, regs), 3);

    init(&b);
    outbind_set_proto(&b, proto_named("DSHOT600"));
    CHECK(outbind_toggle(&b, idx(7)));
    CHECK_EQ(outbind_to_slots(&b, regs), 1);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_PIN), 7);
    for (uint8_t s = 1; s < LINK_OUT_SLOTS; ++s) {
        CHECK_EQ(slot_reg(regs, s, LINK_OS_DRIVER), LINK_DRIVER_NONE);
    }
}

TEST_CASE(ppm_claims_the_whole_channel_range_on_its_one_pin)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(2)));

    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 1);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_DRIVER), LINK_DRIVER_PPM);
    CHECK_EQ(LINK_OS_CHANNELS(slot_reg(regs, 0, LINK_OS_RANGE)), 8);
}

TEST_CASE(the_two_dshot_drivers_are_told_apart_on_the_wire)
{
    outbind_t b;
    uint16_t regs[LINK_OS_COUNT];

    init(&b);
    outbind_set_proto(&b, proto_named("DSHOT600"));
    CHECK(outbind_toggle(&b, idx(4)));
    (void)outbind_to_slots(&b, regs);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_DRIVER), LINK_DRIVER_DSHOT);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_RATE_HZ), 600);

    /* Given back, then bound again under the other entry.  Choosing a
     * protocol says which set is being edited, so the pin has to leave the
     * first set before the second can have it. */
    CHECK(outbind_toggle(&b, idx(4)));
    outbind_set_proto(&b, proto_named("DSHOT300 BIDIR"));
    CHECK(outbind_toggle(&b, idx(4)));
    (void)outbind_to_slots(&b, regs);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_DRIVER), LINK_DRIVER_DSHOT_BIDIR);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_RATE_HZ), 300);
}

TEST_CASE(a_throttle_protocol_makes_throttles_and_a_pulse_one_makes_surfaces)
{
    outbind_t b;
    uint16_t cc[LINK_CC_COUNT];

    /* The role decides where a channel goes when it stops being commanded.
     * A throttle that rests centered is a motor at half power. */
    init(&b);
    outbind_set_proto(&b, proto_named("DSHOT600"));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(outbind_toggle(&b, idx(1)));
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_THROTTLE);
    /* An untouched channel keeps the schema's default. */
    CHECK_EQ(cc[2 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);

    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_to_chan_cfg(&b, cc, 1100u, 1900u);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    /* The endpoints are a throttle's; a surface keeps the schema's range. */
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MAX_US], LINK_CC_DEFAULT_MAX);
}

TEST_CASE(the_esc_endpoints_reach_the_motor_and_not_the_servo_beside_it)
{
    /* MOTOR PWM and SERVO PWM bound together, the case the OUTPUTS screen
     * allows.  An ESC calibrated on a transmitter sending 985 to 2012us
     * needs 980 and 2020; a servo given that range would rest at 1500, and
     * one given an asymmetric range would rest off center while the motor
     * runs. */
    outbind_t b;
    uint16_t cc[LINK_CC_COUNT];
    init(&b);
    outbind_set_proto(&b, proto_named("MOTOR PWM"));
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(1)));
    outbind_to_chan_cfg(&b, cc, 980u, 2020u);

    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], 980);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MAX_US], 2020);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_MAX_US], LINK_CC_DEFAULT_MAX);
}

TEST_CASE(endpoints_the_page_would_refuse_are_ignored_rather_than_written)
{
    outbind_t b;
    uint16_t cc[LINK_CC_COUNT];
    init(&b);
    outbind_set_proto(&b, proto_named("MOTOR PWM"));
    CHECK(outbind_toggle(&b, idx(0)));

    /* The page refuses these with BAD_VALUE, so writing them would make the
     * whole write fail and take the roles down with it. */
    outbind_to_chan_cfg(&b, cc, 100u, 9000u);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MAX_US], LINK_CC_DEFAULT_MAX);
    outbind_to_chan_cfg(&b, cc, 2000u, 1000u);      /* inverted */
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);
}

TEST_CASE(what_this_writes_is_what_the_bank_accepts)
{
    /* The page and the bank are the two halves that must agree: a selection
     * the screen allowed and the bank refuses is an output that reads back
     * as configured and never moves. */
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    static const uint8_t gp[4] = { 0, 1, 20, 28 };
    for (unsigned i = 0; i < 4u; ++i) { CHECK(outbind_toggle(&b, idx(gp[i]))); }

    uint16_t slots[LINK_OS_ALL] = { 0 };
    const uint8_t n = outbind_to_slots(&b, slots);

    outputs_t o;
    outputs_init(&o, 0u);
    outputs_reserve_pins(&o, outbind_reserved_mask(BOARD));
    outputs_slots_apply(&o, slots);
    for (uint8_t s = 0; s < n; ++s) {
        if (o.slot[s].driver == OUT_DRIVER_NONE) {
            T_FAIL("slot %u was written and the bank refused it", s);
        }
        CHECK_EQ(o.slot[s].pin, gp[s]);
    }
}

/* ------------------------------------------------------- reading it back */

/*
 * S.BUS and S.BUS FAST are PPM's shape: one pin, 8 channels, surfaces.  Their
 * rates are the two frame periods, 71Hz (14000us) and 143Hz (7000us), and
 * the pages they render to read back as the entry.  Without the capability
 * of the IOmcu a pin cannot be given to either.
 */
TEST_CASE(the_s_bus_entries_are_one_pin_of_eight_channels_offered_by_capability)
{
    static const struct { const char *name; uint16_t rate; } k[] = {
        { "S.BUS", 71u }, { "S.BUS FAST", 143u },
    };
    for (unsigned n = 0; n < 2u; ++n) {
        outbind_set_sbus(true);
        uint8_t proto = 0u;
        for (uint8_t i = 1; i < OUTBIND_PROTOS; ++i) {
            if (strcmp(outbind_protos()[i].name, k[n].name) == 0) {
                proto = i;
            }
        }
        CHECK_EQ(proto, OUTBIND_PROTO_SBUS + n);
        const outbind_proto_t *p = &outbind_protos()[proto];
        CHECK_EQ(p->driver, OUT_DRIVER_SBUS);
        CHECK_EQ(p->rate, k[n].rate);
        CHECK_EQ(p->max_pins, 1u);
        CHECK_EQ(p->channels, 8u);
        CHECK_EQ(p->role, OUT_ROLE_SURFACE);
        CHECK(outbind_proto_offered(proto));

        outbind_t b;
        outbind_init(&b);
        outbind_set_board(&b, BOARD);
        outbind_set_proto(&b, proto);
        CHECK(outbind_can_add(&b, idx(5u)));
        CHECK(outbind_toggle(&b, idx(5u)));
        CHECK(!outbind_can_add(&b, idx(4u)));        /* one pin only */
        uint16_t slots[LINK_OS_COUNT];
        CHECK_EQ(outbind_to_slots(&b, slots), 1);
        CHECK_EQ(slots[LINK_OS_DRIVER], LINK_DRIVER_SBUS);
        CHECK_EQ(slots[LINK_OS_RATE_HZ], k[n].rate);
        CHECK_EQ(slots[LINK_OS_RANGE], LINK_OS_RANGE_OF(0u, 8u));
        uint16_t cfg[LINK_CC_COUNT];
        outbind_to_chan_cfg(&b, cfg, 1000u, 2000u);
        for (unsigned c = 0; c < 8u; ++c) {
            CHECK_EQ(cfg[c * LINK_CC_STRIDE + LINK_CC_ROLE],
                     LINK_CC_ROLE_SURFACE);
        }
        outbind_t back;
        CHECK(outbind_from_slots(&back, BOARD, slots, cfg));
        CHECK_EQ(back.proto, proto);
        CHECK(back.pins[proto] == b.pins[proto]);
        CHECK_EQ(outbind_role_proto(slots, cfg, OUT_ROLE_SURFACE), proto);

        /* The IOmcu reports no S.BUS: no pin can be given to the entry, and
         * a page that already holds one still reads back. */
        outbind_set_sbus(false);
        CHECK(!outbind_proto_offered(proto));
        CHECK(!outbind_can_add(&b, idx(4u)));
        outbind_t other;
        outbind_init(&other);
        outbind_set_board(&other, BOARD);
        outbind_set_proto(&other, proto);
        CHECK(!outbind_toggle(&other, idx(5u)));
        CHECK(outbind_from_slots(&back, BOARD, slots, cfg));
    }
    CHECK_EQ(outbind_list_cols(), 1u);
    outbind_set_sbus(true);
    CHECK_EQ(outbind_list_cols(), 2u);
    CHECK(!outbind_proto_offered((uint8_t)OUTBIND_PROTOS));
}

TEST_CASE(a_selection_survives_the_round_trip_through_the_page)
{
    /* The panel asks the IOmcu what its outputs are rather than
     * remembering: what comes back has to be what was sent. */
    /* Every entry the catalogue offers, so an entry added later is covered
     * by the fact that it is offered rather than by remembering to list it
     * here. */
    for (uint8_t k = 1; k < OUTBIND_PROTOS; ++k) {
        const char *const name = outbind_protos()[k].name;
        outbind_t a, back;
        init(&a);
        outbind_set_proto(&a, k);
        static const uint8_t gp[3] = { 0, 7, 22 };
        for (unsigned i = 0; i < 3u; ++i) { (void)outbind_toggle(&a, idx(gp[i])); }

        uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
        (void)outbind_to_slots(&a, regs);
        outbind_to_chan_cfg(&a, cc, 1000u, 2000u);
        if (!outbind_from_slots(&back, BOARD, regs, cc)) {
            T_FAIL("%s did not read back at all", name);
        }
        if (back.proto != a.proto
            || memcmp(back.pins, a.pins, sizeof(a.pins)) != 0) {
            T_FAIL("%s came back as proto %u pins %08lX, not %u / %08lX",
                   name, back.proto, (unsigned long)back.pins[back.proto],
                   a.proto, (unsigned long)a.pins[a.proto]);
        }
    }
}

TEST_CASE(two_protocols_at_once_are_the_ordinary_case)
{
    outbind_t a, back;
    init(&a);
    const uint8_t pwm   = proto_named("SERVO PWM");
    const uint8_t dshot = proto_named("DSHOT600");

    /*
     * Servos on GP0 and GP7 with an ESC on GP4 between them.  The ESC's pin
     * sits inside the servos' range, so this page says slots follow pin
     * order across protocols rather than one protocol's pins and then the
     * next.
     */
    outbind_set_proto(&a, pwm);
    CHECK(outbind_toggle(&a, idx(0)));
    CHECK(outbind_toggle(&a, idx(7)));
    outbind_set_proto(&a, dshot);
    CHECK(outbind_toggle(&a, idx(4)));

    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&a, regs), 3);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_PIN), 0);
    CHECK_EQ(slot_reg(regs, 0, LINK_OS_DRIVER), LINK_DRIVER_PWM);
    CHECK_EQ(slot_reg(regs, 1, LINK_OS_PIN), 4);
    CHECK_EQ(slot_reg(regs, 1, LINK_OS_DRIVER), LINK_DRIVER_DSHOT);
    CHECK_EQ(slot_reg(regs, 2, LINK_OS_PIN), 7);
    CHECK_EQ(slot_reg(regs, 2, LINK_OS_DRIVER), LINK_DRIVER_PWM);

    /* Channels count up with the pins, whichever protocol holds them. */
    for (uint8_t k = 0; k < 3u; ++k) {
        CHECK_EQ(LINK_OS_FIRST(slot_reg(regs, k, LINK_OS_RANGE)), k);
        CHECK_EQ(LINK_OS_CHANNELS(slot_reg(regs, k, LINK_OS_RANGE)), 1);
    }

    CHECK(outbind_from_slots(&back, BOARD, regs, NULL));
    CHECK_EQ(memcmp(back.pins, a.pins, sizeof(a.pins)), 0);
    /* Opened on the lowest-numbered protocol the page uses, so the choice
     * does not depend on which slot happened to come first. */
    CHECK_EQ(back.proto, pwm < dshot ? pwm : dshot);

    /*
     * The roles are mixed to match.  A throttle that centers is a motor at
     * half power, so the ESC's channel has to be a throttle while the servo
     * channels either side of it stay surfaces.
     */
    uint16_t cc[LINK_CC_COUNT];
    outbind_to_chan_cfg(&a, cc, 1000, 2000);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_THROTTLE);
    CHECK_EQ(cc[2 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
}

TEST_CASE(a_motor_and_a_servo_on_the_same_pulse_read_back_apart)
{
    /*
     * SERVO PWM and MOTOR PWM are one driver at one rate: the slots page
     * cannot tell them apart, and the role on the CHAN_CFG page is the only
     * thing that can.  Reading a motor back as a servo would rest an ESC
     * (electronic speed controller) at mid-span, which is half throttle.
     */
    const uint8_t servo = proto_named("SERVO PWM");
    const uint8_t motor = proto_named("MOTOR PWM");
    CHECK(servo != 0 && motor != 0 && servo != motor);

    const uint8_t which[2] = { servo, motor };
    const uint16_t want[2] = { LINK_CC_ROLE_SURFACE, LINK_CC_ROLE_THROTTLE };
    for (unsigned k = 0; k < 2u; ++k) {
        outbind_t a, back;
        init(&a);
        outbind_set_proto(&a, which[k]);
        (void)outbind_toggle(&a, idx(0));

        uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
        (void)outbind_to_slots(&a, regs);
        outbind_to_chan_cfg(&a, cc, 1000u, 2000u);
        CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], want[k]);

        CHECK(outbind_from_slots(&back, BOARD, regs, cc));
        CHECK_EQ(back.proto, which[k]);
        CHECK_EQ(back.pins[which[k]], a.pins[which[k]]);
    }
}

TEST_CASE(a_mixed_page_keeps_each_slot_on_its_own_entry)
{
    /* A servo on GP0 and a motor on GP4, both PWM at 50Hz.  Each slot is
     * read by its own channel's role, not by the first slot's. */
    outbind_t a, back;
    init(&a);
    outbind_set_proto(&a, proto_named("SERVO PWM"));
    (void)outbind_toggle(&a, idx(0));
    outbind_set_proto(&a, proto_named("MOTOR PWM"));
    (void)outbind_toggle(&a, idx(4));

    uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    (void)outbind_to_slots(&a, regs);
    outbind_to_chan_cfg(&a, cc, 1000u, 2000u);
    CHECK_EQ(cc[0 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_SURFACE);
    CHECK_EQ(cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE], LINK_CC_ROLE_THROTTLE);

    CHECK(outbind_from_slots(&back, BOARD, regs, cc));
    CHECK_EQ(memcmp(back.pins, a.pins, sizeof(a.pins)), 0);
}

TEST_CASE(without_the_roles_a_pulse_slot_reads_as_the_first_entry)
{
    /*
     * The stated fallback: with no CHAN_CFG page there is nothing to
     * separate the two entries, so the first match stands.  It is recorded
     * here because it is what a caller that passes NULL gets, and the panel
     * therefore reads both pages or shows nothing.
     */
    outbind_t a, back;
    init(&a);
    outbind_set_proto(&a, proto_named("MOTOR PWM"));
    (void)outbind_toggle(&a, idx(0));

    uint16_t regs[LINK_OS_COUNT];
    (void)outbind_to_slots(&a, regs);
    CHECK(outbind_from_slots(&back, BOARD, regs, NULL));
    CHECK_EQ(back.proto, proto_named("SERVO PWM"));
}

/* ---------------------------------------- the protocol a role is driven by */

/* The pages for @p n (protocol, GPIO) pairs, as OUTPUTS writes them. */
static void pages_of(const uint8_t *proto, const uint8_t *gpio, int n,
                     uint16_t *regs, uint16_t *cc)
{
    outbind_t a;
    init(&a);
    for (int i = 0; i < n; ++i) {
        outbind_set_proto(&a, proto[i]);
        CHECK(outbind_toggle(&a, idx(gpio[i])));
    }
    (void)outbind_to_slots(&a, regs);
    outbind_to_chan_cfg(&a, cc, 1000u, 2000u);
}

/*
 * MOTOR & ESC's TARGET row names the protocol the throttle runs on: 0 for
 * none, the catalogue entry for one, MIXED for two.  A slot no entry
 * describes is no protocol alone and makes a known one MIXED.
 */
TEST_CASE(the_throttles_protocol_is_read_from_the_pages)
{
    uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    const uint8_t servo = proto_named("SERVO PWM");
    const uint8_t motor = proto_named("MOTOR PWM");
    const uint8_t d300  = proto_named("DSHOT300");
    const uint8_t d600b = proto_named("DSHOT600 BIDIR");
    CHECK(servo && motor && d300 && d600b);
    CHECK_EQ(OUTBIND_PROTO_MIXED, 0xFF);
    CHECK(OUTBIND_PROTOS < OUTBIND_PROTO_MIXED);

    /* No pages, and an empty page: none. */
    outputs_slots_defaults(regs);
    outputs_chan_cfg_defaults(cc);
    CHECK_EQ(outbind_role_proto(NULL, cc, OUT_ROLE_THROTTLE), 0);
    CHECK_EQ(outbind_role_proto(regs, NULL, OUT_ROLE_THROTTLE), 0);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), 0);

    /* One pin, then two pins of one protocol. */
    pages_of((const uint8_t[]){ d300 }, (const uint8_t[]){ 0 }, 1, regs, cc);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), d300);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_SURFACE), 0);
    pages_of((const uint8_t[]){ d600b, d600b }, (const uint8_t[]){ 0, 1 }, 2,
             regs, cc);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), d600b);

    /* MOTOR PWM by its role beside a servo on the same pulse: the servo is
     * no throttle. */
    pages_of((const uint8_t[]){ servo, motor }, (const uint8_t[]){ 0, 4 }, 2,
             regs, cc);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), motor);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_SURFACE), servo);

    /* Two throttle protocols: MIXED, whichever comes first. */
    pages_of((const uint8_t[]){ d300, motor }, (const uint8_t[]){ 0, 4 }, 2,
             regs, cc);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE),
             OUTBIND_PROTO_MIXED);
    pages_of((const uint8_t[]){ motor, d300 }, (const uint8_t[]){ 0, 4 }, 2,
             regs, cc);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE),
             OUTBIND_PROTO_MIXED);

    /* A rate no entry has: alone, no protocol; beside a known one, MIXED. */
    pages_of((const uint8_t[]){ d300 }, (const uint8_t[]){ 0 }, 1, regs, cc);
    regs[LINK_OS_RATE_HZ] = 123u;
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), 0);
    pages_of((const uint8_t[]){ d300, d300 }, (const uint8_t[]){ 0, 1 }, 2,
             regs, cc);
    regs[1u * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 123u;
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE),
             OUTBIND_PROTO_MIXED);

    /* A slot whose first channel is off the page reads as a surface, so it
     * drives no throttle. */
    pages_of((const uint8_t[]){ d300 }, (const uint8_t[]){ 0 }, 1, regs, cc);
    regs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(LINK_OUT_CHANNELS, 1);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), 0);
}

TEST_CASE(a_slot_naming_a_channel_off_the_page_does_not_read_past_the_roles)
{
    /*
     * The range field is whatever is on the page, and the roles are read by
     * it.  A first channel of eight is off an eight-channel page, so it
     * indexes past the CHAN_CFG array the caller handed in; the page is
     * refused either way, but the read must not happen first.
     */
    outbind_t b;
    uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    outputs_slots_defaults(regs);
    outputs_chan_cfg_defaults(cc);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[LINK_OS_PIN]     = 0;
    regs[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(LINK_OUT_CHANNELS, 1);
    regs[LINK_OS_RATE_HZ] = 50;
    CHECK(!outbind_from_slots(&b, BOARD, regs, cc));
    CHECK_EQ(outbind_chosen(&b), 0);
}

TEST_CASE(an_empty_page_reads_back_as_nothing_configured)
{
    uint16_t regs[LINK_OS_COUNT];
    outputs_slots_defaults(regs);
    outbind_t b;
    CHECK(outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(b.proto, 0);
    CHECK_EQ(outbind_chosen(&b), 0);
}

TEST_CASE(a_page_this_screen_cannot_describe_is_refused_rather_than_guessed)
{
    uint16_t regs[LINK_OS_COUNT];
    outbind_t b;

    /* One pin, two slots: the page names GP0 twice, so no selection renders
     * back to it however the two are read. */
    outputs_slots_defaults(regs);
    regs[0 * LINK_OS_STRIDE + LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[0 * LINK_OS_STRIDE + LINK_OS_PIN]     = 0;
    regs[0 * LINK_OS_STRIDE + LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    regs[0 * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 50;
    regs[1 * LINK_OS_STRIDE + LINK_OS_DRIVER]  = LINK_DRIVER_DSHOT;
    regs[1 * LINK_OS_STRIDE + LINK_OS_PIN]     = 0;
    regs[1 * LINK_OS_STRIDE + LINK_OS_RANGE]   = LINK_OS_RANGE_OF(1, 1);
    regs[1 * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 600;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(outbind_chosen_total(&b), 0);

    /* A rate no entry offers. */
    outputs_slots_defaults(regs);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[LINK_OS_PIN]     = 0;
    regs[LINK_OS_RATE_HZ] = 137;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));

    /* A pin that is not on the header, so the screen has no cell for it. */
    outputs_slots_defaults(regs);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[LINK_OS_PIN]     = 24;
    regs[LINK_OS_RATE_HZ] = 50;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
}

TEST_CASE(a_reserved_pin_on_the_page_is_refused_on_the_way_back)
{
    /*
     * The page stores what was written; the bank refuses a reserved pin only
     * at apply.  So a page can name GP10 with nothing driving it, and reading
     * that back as ticked would show a binding the bank never accepted -- and
     * one the screen would not let the operator tick again.
     */
    uint16_t regs[LINK_OS_COUNT];
    outputs_slots_defaults(regs);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[LINK_OS_PIN]     = 10;               /* CAN SCK */
    regs[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    regs[LINK_OS_RATE_HZ] = 50;

    outbind_t b;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(outbind_chosen(&b), 0);
    CHECK_EQ(b.proto, 0);

    regs[LINK_OS_PIN] = 3;                    /* the heartbeat line */
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
}

TEST_CASE(a_pin_wider_than_a_pin_is_refused_before_it_is_narrowed)
{
    /* The register is sixteen bits and a pin is eight.  Narrowed first,
     * 0x0100 becomes GP0, and a page naming a pin that cannot exist would
     * read back as a binding on the first pin of the header. */
    uint16_t regs[LINK_OS_COUNT];
    outputs_slots_defaults(regs);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    regs[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    regs[LINK_OS_RATE_HZ] = 50;

    outbind_t b;
    static const uint16_t bad[] = { 0x0100u, 0x0103u, 64u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        regs[LINK_OS_PIN] = bad[i];
        if (outbind_from_slots(&b, BOARD, regs, NULL)) {
            T_FAIL("pin 0x%04X was accepted, as %u pin(s)",
                   bad[i], outbind_chosen(&b));
        }
    }
    /* And the widest pin that is real still works. */
    regs[LINK_OS_PIN] = 28u;
    CHECK(outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(outbind_chosen(&b), 1);
}

TEST_CASE(a_page_that_does_not_render_back_to_itself_is_refused)
{
    uint16_t regs[LINK_OS_COUNT];
    outbind_t b;

    /* PPM carries eight channels on its pin.  A slot claiming one is a page
     * this screen cannot show: it would draw PPM and mean something else. */
    /*
     * The rate comes from the catalogue rather than a literal: PPM's is the
     * fastest frame eight channels fit in, and a page carrying any other
     * rate is one this screen could not have produced.
     *
     * Looked up by driver, not by index. The table's order is what the
     * protocol list on the screen shows, so it is arranged for an operator
     * and may be rearranged for one.
     */
    uint16_t ppm_hz = 0;
    for (uint8_t p = 0; p < OUTBIND_PROTOS; ++p) {
        if (outbind_protos()[p].driver == OUT_DRIVER_PPM) {
            ppm_hz = outbind_protos()[p].rate;
        }
    }
    CHECK(ppm_hz != 0);
    outputs_slots_defaults(regs);
    regs[LINK_OS_DRIVER]  = LINK_DRIVER_PPM;
    regs[LINK_OS_PIN]     = 0;
    regs[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    regs[LINK_OS_RATE_HZ] = ppm_hz;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));

    /* ... and with the right count it is fine. */
    regs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0, 8);
    CHECK(outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(outbind_chosen(&b), 1);

    /* Two PPM slots: more pins than the protocol takes, so a binding the
     * operator could never have made and cannot reproduce. */
    regs[LINK_OS_STRIDE + LINK_OS_DRIVER]  = LINK_DRIVER_PPM;
    regs[LINK_OS_STRIDE + LINK_OS_PIN]     = 1;
    regs[LINK_OS_STRIDE + LINK_OS_RANGE]   = LINK_OS_RANGE_OF(8, 8);
    regs[LINK_OS_STRIDE + LINK_OS_RATE_HZ] = ppm_hz;
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
    CHECK_EQ(outbind_chosen(&b), 0);

    /* A first-channel field that does not follow the slot order. */
    outputs_slots_defaults(regs);
    for (uint8_t k = 0; k < 2u; ++k) {
        uint16_t *r = &regs[(size_t)k * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
        r[LINK_OS_PIN]     = k;
        r[LINK_OS_RATE_HZ] = 50;
        r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(k, 1);
    }
    CHECK(outbind_from_slots(&b, BOARD, regs, NULL));
    regs[LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(5, 1);
    CHECK(!outbind_from_slots(&b, BOARD, regs, NULL));
}

/* --------------------------------------------------------- more than one */

TEST_CASE(a_board_this_build_does_not_know_offers_nothing)
{
    /* Zero is both "nothing answered" and "answered with an identity this
     * build has never heard of", and the safe response to each is the same. */
    CHECK(outbind_board(OUTBIND_BOARD_UNKNOWN) == NULL);
    CHECK(outbind_board(9999) == NULL);
    CHECK(outbind_pins(9999) == NULL);
    CHECK_EQ(outbind_pin_count(9999), 0);

    outbind_t b;
    outbind_init(&b);
    CHECK_EQ(b.board, (uint16_t)OUTBIND_BOARD_UNKNOWN);
    /* Deliberately the widest catalogue any board has: an unknown board has
     * none, so every index including ones past the end must be refused
     * rather than reaching an array. */
    for (uint8_t i = 0; i < OUTBIND_PINS; ++i) {
        CHECK(!outbind_can_add(&b, i));
        CHECK(!outbind_toggle(&b, i));
    }
    outbind_set_proto(&b, 1);
    CHECK(!outbind_toggle(&b, 0));
    CHECK_EQ(outbind_chosen(&b), 0);

    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 0);
}

TEST_CASE(an_unknown_board_reserves_every_pin_rather_than_none)
{
    /* The direction of the failure is the point.  Reserving everything is a
     * bench that will not drive; reserving nothing is an output on the
     * heartbeat line. */
    CHECK_EQ(outbind_reserved_mask(9999), ~(uint64_t)0u);
    CHECK_EQ(outbind_reserved_mask(OUTBIND_BOARD_UNKNOWN), ~(uint64_t)0u);
    CHECK(outbind_reserved_mask(BOARD) != ~(uint64_t)0u);
}

TEST_CASE(changing_board_drops_the_selection)
{
    /* A bit in `pins` is an index into one board's catalogue.  Carried
     * across, it would bind whatever happens to sit at that index on the
     * board actually connected -- a different pin, or none. */
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(outbind_toggle(&b, idx(5)));
    CHECK_EQ(outbind_chosen(&b), 2);

    outbind_set_board(&b, 9999);
    CHECK_EQ(outbind_chosen(&b), 0);
    CHECK_EQ(b.proto, 0);
    CHECK_EQ(b.board, 9999);

    /* Setting the board it already has is not a change and clears nothing. */
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_set_board(&b, BOARD);
    CHECK_EQ(outbind_chosen(&b), 1);
}

TEST_CASE(a_page_is_read_against_the_board_that_sent_it)
{
    outbind_t a, back;
    init(&a);
    outbind_set_proto(&a, proto_named("DSHOT600"));
    CHECK(outbind_toggle(&a, idx(7)));

    uint16_t regs[LINK_OS_COUNT];
    (void)outbind_to_slots(&a, regs);

    CHECK(outbind_from_slots(&back, BOARD, regs, NULL));
    CHECK_EQ(back.board, BOARD);
    CHECK_EQ(memcmp(back.pins, a.pins, sizeof(a.pins)), 0);

    /* The same registers against a board this build cannot map are refused,
     * not reinterpreted. */
    CHECK(!outbind_from_slots(&back, 9999, regs, NULL));
    CHECK_EQ(outbind_chosen(&back), 0);
    CHECK_EQ(back.board, 9999);
}

TEST_CASE(every_board_in_the_table_is_answerable)
{
    /* The table itself, not a guessed range of identities: a board added
     * later with an id outside such a range would be skipped by exactly the
     * test meant to hold it. */
    CHECK(outbind_board_count() >= 1);
    CHECK(outbind_board_at(outbind_board_count()) == NULL);
    for (uint8_t n = 0; n < outbind_board_count(); ++n) {
        const outbind_board_t *bd = outbind_board_at(n);
        const uint16_t id = (bd != NULL) ? bd->id : 0u;
        if (bd == NULL) { T_FAIL("board %u is not there", n); return; }
        /* and it is findable by the identity it reports */
        if (outbind_board(id) != bd) {
            T_FAIL("board %u is in the table and not findable by id %u",
                   n, id);
        }
        if (id == OUTBIND_BOARD_UNKNOWN) {
            T_FAIL("board %u claims the unknown identity", n);
        }
        if (bd->name == NULL || bd->pins == NULL || bd->count == 0u) {
            T_FAIL("board %u is in the table but describes nothing", id);
        }
        if (bd->count > OUTBIND_PINS) {
            T_FAIL("board %u has %u pins; OUTBIND_PINS is %u",
                   id, bd->count, (unsigned)OUTBIND_PINS);
        }
        /* The catalogue is in GPIO order and every reserved pin says what
         * holds it, on every board. */
        for (uint8_t i = 0; i < bd->count; ++i) {
            if (i > 0 && bd->pins[i].gpio <= bd->pins[i-1].gpio) {
                T_FAIL("board %u entry %u is out of order", id, i);
            }
            if (bd->pins[i].reserved && bd->pins[i].held_by == NULL) {
                T_FAIL("board %u reserves GP%u without saying what has it",
                       id, bd->pins[i].gpio);
            }
        }
    }
}

TEST_CASE(nothing_can_be_chosen_on_a_board_that_is_soldered)
{
    /*
     * A soldered board without roles is held against a board built here:
     * the one in the table has roles (test_board_fix.c).  That is the whole
     * reason outbind_pin_selectable() takes the board: a rule nothing can
     * exercise is a rule nobody knows is broken.
     */
    outbind_board_t fixed = *outbind_board(BOARD);
    fixed.fixed = true;
    for (uint8_t i = 0; i < fixed.count; ++i) {
        if (outbind_pin_selectable(&fixed, i)) {
            T_FAIL("a soldered board still offered pin %u", i);
        }
    }

    /* The same board, not soldered, offers everything that is not reserved. */
    outbind_board_t open_b = *outbind_board(BOARD);
    open_b.fixed = false;
    uint8_t offered = 0;
    for (uint8_t i = 0; i < open_b.count; ++i) {
        if (outbind_pin_selectable(&open_b, i)) { ++offered; }
        CHECK_EQ(outbind_pin_selectable(&open_b, i), !open_b.pins[i].reserved);
    }
    CHECK_EQ(offered, 20);          /* 26 on the header, six of them taken */

    CHECK(!outbind_pin_selectable(NULL, 0));
    CHECK(!outbind_pin_selectable(&open_b, open_b.count));
}

TEST_CASE(a_soldered_board_refuses_both_directions)
{
    /*
     * Refusing only additions would let an operator untick an output that is
     * physically wired, and the page written from that would take away a
     * driver the board still has a connector for.  A soldered board
     * without roles is built here; the carrier's are in test_board_fix.c.
     */
    outbind_board_t fixed = *outbind_board(BOARD);
    fixed.fixed = true;
    for (uint8_t i = 0; i < fixed.count; ++i) {
        CHECK(!outbind_pin_selectable(&fixed, i));
    }

    /* And on a board that is not soldered, undoing still always works --
     * PPM is full at one pin and the operator must be able to change it. */
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(!outbind_can_add(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_chosen(&b), 0);
}

TEST_CASE(a_bit_above_the_board_cannot_survive)
{
    /*
     * outbind_t is a plain struct and the panel copies one off the wire, so
     * a bit above the board's width can arrive.  The trim walks the board's
     * own width, so anything above it would outlive every protocol change
     * and leave the count and the mask disagreeing.
     */
    outbind_t b;
    init(&b);
    const uint8_t pwm = proto_named("SERVO PWM");
    outbind_set_proto(&b, pwm);
    CHECK(outbind_toggle(&b, idx(0)));

    b.pins[pwm] |= (uint32_t)1u << 30;            /* no such pin on any board */
    outbind_set_proto(&b, proto_named("DSHOT600"));
    CHECK_EQ(b.pins[pwm] & ((uint32_t)1u << 30), 0u);
    CHECK_EQ(outbind_chosen_total(&b), 1);

    /* One pin cannot be two protocols'.  The lower-numbered one keeps it, so
     * what a struct from outside reads back as does not depend on the order
     * the sets happen to be walked in. */
    outbind_t d;
    init(&d);
    const uint8_t dshot = proto_named("DSHOT600");
    d.pins[pwm]   = (uint32_t)1u << idx(0);
    d.pins[dshot] = (uint32_t)1u << idx(0);
    outbind_trim(&d);
    CHECK_EQ(outbind_group_of(&d, idx(0)), pwm < dshot ? pwm : dshot);
    CHECK_EQ(outbind_chosen_total(&d), 1);

    /*
     * And a struct claiming more than the page holds is cut to what would be
     * written.  Eight PWM pins and one DShot pin is within what either
     * protocol takes on its own -- both cap at eight -- and one slot past
     * what the page has.  The ninth pin is the highest, so it is the one the
     * walk runs out of room for.
     */
    outbind_t f;
    init(&f);
    static const uint8_t free_gp[8] = { 0, 1, 2, 4, 5, 6, 7, 13 };
    f.pins[pwm] = 0u;
    for (unsigned i = 0; i < sizeof(free_gp) / sizeof(free_gp[0]); ++i) {
        f.pins[pwm] |= (uint32_t)1u << idx(free_gp[i]);
    }
    f.pins[dshot] = (uint32_t)1u << idx(14);
    outbind_trim(&f);
    CHECK_EQ(outbind_chosen_total(&f), LINK_OUT_SLOTS);
    CHECK_EQ(outbind_channels_used(&f), LINK_OUT_CHANNELS);
    CHECK_EQ(outbind_group_of(&f, idx(14)), 0);   /* no room, so not ticked */
    CHECK_EQ(outbind_group_of(&f, idx(13)), pwm);

    /* What survives is exactly what the page carries. */
    uint16_t fr[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&f, fr), LINK_OUT_SLOTS);
    outbind_t fb;
    CHECK(outbind_from_slots(&fb, BOARD, fr, NULL));
    CHECK_EQ(memcmp(fb.pins, f.pins, sizeof(f.pins)), 0);

    /*
     * The channel budget stops the walk the same way.  PPM on the lowest pin
     * renders all eight channels, so a PWM pin above it has no channel to
     * render into and is not left ticked.
     */
    outbind_t q;
    init(&q);
    q.pins[proto_named("PPM")] = (uint32_t)1u << idx(0);
    q.pins[pwm]                = (uint32_t)1u << idx(1);
    outbind_trim(&q);
    CHECK_EQ(outbind_group_of(&q, idx(0)), proto_named("PPM"));
    CHECK_EQ(outbind_group_of(&q, idx(1)), 0);
    CHECK_EQ(outbind_channels_used(&q), LINK_OUT_CHANNELS);

    /* A reserved pin cannot arrive bound either. */
    outbind_t r;
    init(&r);
    r.pins[pwm] = (uint32_t)1u << idx(3);         /* GP3 is the heartbeat */
    outbind_trim(&r);
    CHECK_EQ(outbind_chosen_total(&r), 0);

    /* Nothing survives a protocol change on a board with no catalogue. */
    outbind_t u;
    outbind_init(&u);
    for (uint8_t g = 0; g < OUTBIND_PROTOS; ++g) {
        u.pins[g] = 0xFFFFFFFFu;
    }
    outbind_set_proto(&u, 1);
    CHECK_EQ(outbind_chosen_total(&u), 0);
}

/* ------------------------------------------------ a board that describes itself */

#define LEARNED ((uint16_t)4242)

TEST_CASE(a_board_can_describe_itself_and_read_back_the_same)
{
    /* The board this build knows, rendered to the page and learned under an
     * identity the build has never heard of: what comes back has to be the
     * same catalogue, because it is the same board. */
    uint16_t regs[LINK_CAT_COUNT];
    outbind_board_to_regs(outbind_board(BOARD), regs);

    CHECK(outbind_board(LEARNED) == NULL);      /* nothing knows it yet */
    CHECK(outbind_learn_board(LEARNED, regs));

    const outbind_board_t *got = outbind_board(LEARNED);
    if (got == NULL) { T_FAIL("a learned board is not answerable"); return; }
    CHECK_EQ(got->id, LEARNED);
    CHECK_EQ(got->count, outbind_pin_count(BOARD));
    CHECK(!got->fixed);

    const outbind_pin_t *mine = outbind_pins(BOARD);
    for (uint8_t i = 0; i < got->count; ++i) {
        if (got->pins[i].gpio != mine[i].gpio
            || got->pins[i].pad != mine[i].pad
            || got->pins[i].reserved != mine[i].reserved) {
            T_FAIL("pin %u came back as GP%u pad %u reserved %d",
                   i, got->pins[i].gpio, got->pins[i].pad,
                   (int)got->pins[i].reserved);
        }
        /* Reserved pins still say what holds them, in the group's words. */
        if (got->pins[i].reserved && got->pins[i].held_by == NULL) {
            T_FAIL("GP%u is reserved and says nothing holds it",
                   got->pins[i].gpio);
        }
    }

    /* And it behaves like a board: the reserved ones cannot be chosen. */
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, LEARNED);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, outbind_index_of(LEARNED, 0)));
    CHECK(!outbind_toggle(&b, outbind_index_of(LEARNED, 3)));   /* heartbeat */
    CHECK_EQ(outbind_chosen(&b), 1);

    outbind_forget_learned();
    CHECK(outbind_board(LEARNED) == NULL);
}

TEST_CASE(a_board_this_build_describes_is_not_the_wires_to_redescribe)
{
    /*
     * Otherwise an IOmcu could rename the pin holding the safety line,
     * or free it.  The compiled catalogue has been read by somebody and
     * cannot change under a running bench.
     */
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(0, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(3, 5, LINK_PIN_FREE);   /* the heartbeat, freed */
    CHECK(!outbind_learn_board(BOARD, regs));

    /* The board is still the one this build describes. */
    const outbind_board_t *bd = outbind_board(BOARD);
    const uint8_t hb = outbind_index_of(BOARD, 3);
    CHECK(bd->pins[hb].reserved);
    CHECK(!outbind_pin_selectable(bd, hb));
}

TEST_CASE(a_catalogue_that_cannot_be_a_board_is_refused_whole)
{
    uint16_t regs[LINK_CAT_COUNT];

    /* Nothing brought out at all. */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    CHECK(!outbind_learn_board(LEARNED, regs));
    CHECK(outbind_board(LEARNED) == NULL);

    /* Out of GPIO order.  The catalogue is walked in order everywhere -- the
     * page is rendered from it and the trim walks it -- so a page that is not
     * ordered is not a catalogue. */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(5, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(2, 2, LINK_PIN_FREE);
    CHECK(!outbind_learn_board(LEARNED, regs));
    CHECK(outbind_board(LEARNED) == NULL);

    /* The same GPIO twice is the same failure: not ascending. */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(7, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(7, 2, LINK_PIN_FREE);
    CHECK(!outbind_learn_board(LEARNED, regs));

    /*
     * The widest GPIO the page can name is 63, because the field is six
     * bits, and OUT_MAX_PIN is 63 -- so no page can name a pin that is not
     * one, and it is learned like any other.
     */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(OUT_MAX_PIN, 1, LINK_PIN_FREE);
    CHECK(outbind_learn_board(LEARNED, regs));
    CHECK_EQ(outbind_board(LEARNED)->pins[0].gpio, OUT_MAX_PIN);
    outbind_forget_learned();

    /* Learning nothing leaves nothing: a half-read catalogue is a pin map
     * that disagrees with the board that sent it. */
    CHECK(outbind_board(LEARNED) == NULL);

    /* Neither identity nor page is trusted to be there. */
    CHECK(!outbind_learn_board(LEARNED, NULL));
    CHECK(!outbind_learn_board((uint16_t)OUTBIND_BOARD_UNKNOWN, regs));
    CHECK(outbind_board((uint16_t)OUTBIND_BOARD_UNKNOWN) == NULL);
}

TEST_CASE(a_catalogue_that_is_refused_leaves_the_last_one_whole)
{
    /*
     * The pins live in one slot, so a page that fails half way through must
     * not be half written over the board already there.  The failure returns
     * false while outbind_board() goes on answering, and it would answer with
     * a count from one board and pins from two.
     */
    uint16_t good[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { good[i] = 0u; }
    good[0] = LINK_CAT_OF(0, 1, LINK_PIN_FREE);
    good[1] = LINK_CAT_OF(1, 2, LINK_PIN_FREE);
    good[2] = LINK_CAT_OF(2, 4, LINK_PIN_HEARTBEAT);
    CHECK(outbind_learn_board(LEARNED, good));
    CHECK_EQ(outbind_board(LEARNED)->count, 3);

    /* Two pins in, then out of order.  Both the good ones are pins the slot
     * already holds, at different pads, so a partial write shows. */
    uint16_t bad[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { bad[i] = 0u; }
    bad[0] = LINK_CAT_OF(0, 31, LINK_PIN_CAN);
    bad[1] = LINK_CAT_OF(9, 32, LINK_PIN_CAN);
    bad[2] = LINK_CAT_OF(4, 34, LINK_PIN_FREE);   /* below GP9: refused here */
    CHECK(!outbind_learn_board((uint16_t)(LEARNED + 1u), bad));

    /* The board that was there is exactly as it was. */
    const outbind_board_t *bd = outbind_board(LEARNED);
    if (bd == NULL) {
        T_FAIL("a refused catalogue took the last one with it");
        return;
    }
    CHECK_EQ(bd->count, 3);
    CHECK_EQ(bd->pins[0].gpio, 0);
    CHECK_EQ(bd->pins[0].pad, 1);
    CHECK(!bd->pins[0].reserved);
    CHECK_EQ(bd->pins[1].gpio, 1);
    CHECK_EQ(bd->pins[1].pad, 2);
    CHECK_EQ(bd->pins[2].gpio, 2);
    CHECK(bd->pins[2].reserved);
    /* And the refused identity was not learned under its own name either. */
    CHECK(outbind_board((uint16_t)(LEARNED + 1u)) == NULL);
    outbind_forget_learned();
}

TEST_CASE(every_hold_the_page_can_carry_says_what_has_the_pin)
{
    /*
     * A pin an output may not have says so under its name, whichever group
     * holds it.  A code the panel has no word for still says the pin is
     * taken rather than saying nothing, because a pin that is greyed with no
     * reason reads as a bug in the screen.
     */
    static const uint8_t holds[] = {
        LINK_PIN_HEARTBEAT, LINK_PIN_CAN, LINK_PIN_FLASH,
        LINK_PIN_DEBUG, LINK_PIN_SENSOR, LINK_PIN_OTHER, 9u,
    };
    static const outbind_holder_t kinds[] = {
        OUTBIND_HOLD_HEARTBEAT, OUTBIND_HOLD_CAN, OUTBIND_HOLD_FLASH,
        OUTBIND_HOLD_DEBUG, OUTBIND_HOLD_SENSOR, OUTBIND_HOLD_IN_USE,
        OUTBIND_HOLD_IN_USE,
    };
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    for (unsigned i = 0; i < sizeof(holds) / sizeof(holds[0]); ++i) {
        regs[i] = LINK_CAT_OF(i, i + 1u, holds[i]);
    }
    /* And one free pin above them, so the board is not entirely reserved. */
    regs[sizeof(holds) / sizeof(holds[0])] =
        LINK_CAT_OF(20, 26, LINK_PIN_FREE);

    CHECK(outbind_learn_board(LEARNED, regs));
    const outbind_board_t *bd = outbind_board(LEARNED);
    for (unsigned i = 0; i < sizeof(holds) / sizeof(holds[0]); ++i) {
        if (!bd->pins[i].reserved) {
            T_FAIL("hold %u left GP%u selectable", holds[i], i);
        }
        if (bd->pins[i].held_by == NULL || bd->pins[i].held_by[0] == '\0') {
            T_FAIL("hold %u says nothing holds GP%u", holds[i], i);
        }
        CHECK(!outbind_pin_selectable(bd, (uint8_t)i));
        CHECK_EQ(bd->pins[i].holder, kinds[i]);
    }
    /* The kind goes back to the code it came from; a code without a kind
     * goes as LINK_PIN_OTHER. */
    uint16_t back[LINK_CAT_COUNT];
    outbind_board_to_regs(bd, back);
    for (unsigned i = 0; i + 1u < sizeof(holds) / sizeof(holds[0]); ++i) {
        CHECK_EQ(back[i], regs[i]);
    }
    CHECK_EQ(LINK_CAT_HOLD(back[6]), LINK_PIN_OTHER);
    /* The free one is still free. */
    CHECK_EQ(bd->pins[sizeof(holds) / sizeof(holds[0])].holder,
             OUTBIND_HOLD_NONE);
    CHECK(bd->pins[sizeof(holds) / sizeof(holds[0])].held_by == NULL);
    CHECK(outbind_pin_selectable(bd,
        (uint8_t)(sizeof(holds) / sizeof(holds[0]))));
    outbind_forget_learned();
}

TEST_CASE(rendering_a_catalogue_is_refused_rather_than_dereferenced)
{
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0xFFFFu; }
    /* No board is not a crash, and the page it renders describes no pins. */
    outbind_board_to_regs(NULL, regs);
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) {
        CHECK_EQ(LINK_CAT_PAD(regs[i]), 0);
    }
    outbind_board_to_regs(outbind_board(BOARD), NULL);   /* nor is no page */
}

TEST_CASE(a_pad_of_zero_ends_the_catalogue)
{
    /*
     * There is no count register.  One would have to live in the identity
     * page, and lengthening that page makes every older IOmcu refuse
     * the identity read and the link never come up.  Pads are numbered from
     * one, so zero is the free way to say there is no pin here.
     */
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(0, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(1, 2, LINK_PIN_FREE);
    /* regs[2] is pad 0, and GP9 below it must not be reached. */
    regs[3] = LINK_CAT_OF(9, 12, LINK_PIN_FREE);
    CHECK(outbind_learn_board(LEARNED, regs));
    const outbind_board_t *got = outbind_board(LEARNED);
    CHECK_EQ(got->count, 2);
    CHECK_EQ(outbind_index_of(LEARNED, 9), got->count);   /* not on it */
    outbind_forget_learned();
}

/* ---------------------------------------------------------------- shape */

/*
 * A catalogue whose pins are on pads the Pico's grounds and rails do not
 * use, for the tests that then learn those. Pad 40 is VBUS: a pin there is
 * refused, and rightly.
 */
static void learn_pin_only_board(void)
{
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    regs[0] = LINK_CAT_OF(0, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(1, 2, LINK_PIN_FREE);
    CHECK(outbind_learn_board(LEARNED, regs));
}

/* Learn a plain catalogue under LEARNED so a shape has a board to belong to. */
static void learn_two_row_board(uint8_t per_side)
{
    uint16_t regs[LINK_CAT_COUNT];
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) { regs[i] = 0u; }
    /* One pin on the first pad and one on the last, so a shape has to place
     * both ends of the numbering. */
    regs[0] = LINK_CAT_OF(0, 1, LINK_PIN_FREE);
    regs[1] = LINK_CAT_OF(1, (uint8_t)(per_side * 2u), LINK_PIN_FREE);
    CHECK(outbind_learn_board(LEARNED, regs));
}

TEST_CASE(the_pico_shape_places_its_pads_where_the_board_has_them)
{
    const outbind_board_t *bd = outbind_board(BOARD);
    if (bd->shape == NULL) {
        T_FAIL("the board this build knows has no shape");
        return;
    }
    const outbind_shape_t *sh = bd->shape;

    uint16_t x1, y1, x20, y20, x21, y21, x40, y40;
    CHECK(outbind_pad_xy(sh, 1,  &x1,  &y1));
    CHECK(outbind_pad_xy(sh, 20, &x20, &y20));
    CHECK(outbind_pad_xy(sh, 21, &x21, &y21));
    CHECK(outbind_pad_xy(sh, 40, &x40, &y40));

    /*
     * The four corners, as the board reads: pad 1 bottom left, 20 bottom
     * right, 21 above it, 40 back at the top left.  This is the order the
     * numbers actually run in on a Pico -- GP16 is opposite GP15, not
     * opposite GP0 -- and getting it backwards is how a picture points at
     * the wrong pad.
     */
    CHECK_EQ(x1, 137);                        /* (5100 - 19 * 254) / 2 */
    CHECK_EQ(y1, 2100 - 161);
    CHECK_EQ(x20, 137 + 19 * 254);
    CHECK_EQ(y20, y1);                        /* same row */
    CHECK_EQ(x21, x20);                       /* directly above pad 20 */
    CHECK_EQ(y21, 161);
    CHECK_EQ(x40, x1);
    CHECK_EQ(y40, y21);

    /* Every step along a row is one pitch. */
    for (uint8_t pad = 2; pad <= 20; ++pad) {
        uint16_t xa, ya, xb, yb;
        CHECK(outbind_pad_xy(sh, (uint8_t)(pad - 1u), &xa, &ya));
        CHECK(outbind_pad_xy(sh, pad, &xb, &yb));
        CHECK_EQ(yb, ya);
        CHECK_EQ((int)(xb - xa), sh->pitch_cmm);
    }

    /*
     * And it agrees with the board itself.  The pad centers were measured
     * off the rectified photograph at 500px for a 51.00mm outline and fit
     * x = 13.55 + 24.888 i pixels; these are the same points from the
     * outline's own numbers, so the two must land together.
     */
    for (uint8_t i = 0; i < 20u; ++i) {
        uint16_t x, y;
        CHECK(outbind_pad_xy(sh, (uint8_t)(i + 1u), &x, &y));
        /* 0.01mm -> px at 500px across 51.00mm, rounded. */
        const int px = (int)(((uint32_t)x * 500u + 2550u) / 5100u);
        const int want = (int)(13.55 + 24.888 * (double)i + 0.5);
        if (px < want - 1 || px > want + 1) {
            T_FAIL("pad %u lands at %d px, the photo has it at %d",
                   i + 1u, px, want);
        }
    }
}

TEST_CASE(a_shape_survives_the_round_trip_through_the_page)
{
    uint16_t regs[LINK_SH_COUNT];
    outbind_shape_to_regs(outbind_board(BOARD), regs);

    learn_two_row_board(20);
    CHECK(outbind_board(LEARNED)->shape == NULL);   /* no shape until read */
    CHECK(outbind_learn_shape(LEARNED, regs));

    const outbind_shape_t *sh = outbind_board(LEARNED)->shape;
    if (sh == NULL) { T_FAIL("a learned shape is not there"); return; }
    const outbind_shape_t *mine = outbind_board(BOARD)->shape;
    CHECK_EQ(sh->width_cmm, mine->width_cmm);
    CHECK_EQ(sh->height_cmm, mine->height_cmm);
    CHECK_EQ(sh->pitch_cmm, mine->pitch_cmm);
    CHECK_EQ(sh->inset_cmm, mine->inset_cmm);
    CHECK_EQ(sh->per_side, mine->per_side);
    CHECK_EQ(sh->corner, mine->corner);

    /* Learning the board again drops the shape: a shape belongs to the board
     * it came with, and drawing the new one with the last one's outline is
     * the failure this page exists to prevent. */
    learn_two_row_board(20);
    CHECK(outbind_board(LEARNED)->shape == NULL);
    outbind_forget_learned();
}

TEST_CASE(a_shape_that_cannot_be_a_board_is_refused)
{
    uint16_t good[LINK_SH_COUNT];
    outbind_shape_to_regs(outbind_board(BOARD), good);
    learn_two_row_board(20);

    uint16_t r[LINK_SH_COUNT];
    /* No pads in a row. */
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) { r[i] = good[i]; }
    r[LINK_SH_LAYOUT] = LINK_SH_LAYOUT_OF(LINK_SH_BOTTOM_LEFT, 0);
    CHECK(!outbind_learn_shape(LEARNED, r));

    /* A corner that is not one. */
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) { r[i] = good[i]; }
    r[LINK_SH_LAYOUT] = LINK_SH_LAYOUT_OF(9, 20);
    CHECK(!outbind_learn_shape(LEARNED, r));

    /* No pitch: every pad would sit on top of the first. */
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) { r[i] = good[i]; }
    r[LINK_SH_PITCH_CMM] = 0u;
    CHECK(!outbind_learn_shape(LEARNED, r));

    /* A row longer than the outline it sits on. */
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) { r[i] = good[i]; }
    r[LINK_SH_WIDTH_CMM] = 1000u;
    CHECK(!outbind_learn_shape(LEARNED, r));

    /* Two rows that do not fit across it. */
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) { r[i] = good[i]; }
    r[LINK_SH_INSET_CMM] = (uint16_t)(good[LINK_SH_HEIGHT_CMM] / 2u);
    CHECK(!outbind_learn_shape(LEARNED, r));

    /* A shape for a board that is not the one here. */
    CHECK(!outbind_learn_shape((uint16_t)(LEARNED + 1u), good));
    CHECK(!outbind_learn_shape(LEARNED, NULL));

    /* None of them took, and the good one still does. */
    CHECK(outbind_board(LEARNED)->shape == NULL);
    CHECK(outbind_learn_shape(LEARNED, good));
    outbind_forget_learned();
}

TEST_CASE(a_shape_must_place_every_pad_the_catalogue_named)
{
    /*
     * The two pages describe one board.  A catalogue naming pad 40 with a
     * shape of ten pads a side has a pin with nowhere to sit, and a pad
     * drawn off the outline is exactly what a drawn board must not do.
     */
    uint16_t sh[LINK_SH_COUNT];
    outbind_shape_to_regs(outbind_board(BOARD), sh);
    learn_two_row_board(20);                  /* names pad 1 and pad 40 */

    sh[LINK_SH_LAYOUT] = LINK_SH_LAYOUT_OF(LINK_SH_BOTTOM_LEFT, 10);
    CHECK(!outbind_learn_shape(LEARNED, sh));
    CHECK(outbind_board(LEARNED)->shape == NULL);
    outbind_forget_learned();
}

TEST_CASE(a_pad_the_shape_does_not_place_is_refused)
{
    const outbind_shape_t *sh = outbind_board(BOARD)->shape;
    uint16_t x, y;
    CHECK(!outbind_pad_xy(sh, 0, &x, &y));            /* pads start at one */
    CHECK(!outbind_pad_xy(sh, 41, &x, &y));           /* past the last row */
    CHECK(!outbind_pad_xy(NULL, 1, &x, &y));
    CHECK(!outbind_pad_xy(sh, 1, NULL, &y));
    CHECK(!outbind_pad_xy(sh, 1, &x, NULL));
}

TEST_CASE(a_corner_on_the_right_numbers_the_row_the_other_way)
{
    /*
     * Pad 1 at the bottom right runs its row leftwards, so it lands exactly
     * where a left-cornered board of the same outline puts its last pad.
     *
     * Reversing along the row, not mirroring across the outline.  The row is
     * centered by integer division, so when (width - span) is odd the two
     * margins differ by one and a mirror moves the whole row by that much
     * instead of only reversing it.  The shapes below are built here rather
     * than learned: outbind_pad_xy() takes the shape, and the point is to
     * compare two of them.
     */
    static const uint16_t widths[] = { 5100u, 5101u };   /* even, then odd */
    for (unsigned w = 0; w < sizeof(widths) / sizeof(widths[0]); ++w) {
        const outbind_shape_t lf = { widths[w], 2100u, 254u, 161u, 20u,
                                     (uint8_t)LINK_SH_BOTTOM_LEFT };
        const outbind_shape_t rt = { widths[w], 2100u, 254u, 161u, 20u,
                                     (uint8_t)LINK_SH_BOTTOM_RIGHT };
        for (uint8_t pad = 1; pad <= 40u; ++pad) {
            /* Pad n from the right is pad (per_side + 1 - n) from the left,
             * within its own row. */
            const uint8_t row_start = (pad > 20u) ? 21u : 1u;
            const uint8_t mirror =
                (uint8_t)(row_start + (20u - 1u) - (pad - row_start));
            uint16_t xr, yr, xl, yl;
            CHECK(outbind_pad_xy(&rt, pad, &xr, &yr));
            CHECK(outbind_pad_xy(&lf, mirror, &xl, &yl));
            if (xr != xl || yr != yl) {
                T_FAIL("width %u: pad %u from the right is at %u,%u; pad %u "
                       "from the left is at %u,%u",
                       widths[w], pad, xr, yr, mirror, xl, yl);
            }
        }
    }
}

TEST_CASE(the_row_sits_in_the_same_place_whichever_end_it_is_numbered_from)
{
    /*
     * The pads are where they are; only the numbering changes.  So the set
     * of positions a row occupies has to be identical for the two corners,
     * including when the centering leaves an odd hundredth of a millimetre
     * on one side.
     */
    const outbind_shape_t lf = { 5101u, 2100u, 254u, 161u, 20u,
                                 (uint8_t)LINK_SH_BOTTOM_LEFT };
    const outbind_shape_t rt = { 5101u, 2100u, 254u, 161u, 20u,
                                 (uint8_t)LINK_SH_BOTTOM_RIGHT };
    for (uint8_t i = 0; i < 20u; ++i) {
        uint16_t xl, yl, xr, yr;
        CHECK(outbind_pad_xy(&lf, (uint8_t)(i + 1u), &xl, &yl));
        /* The same position, reached from the other end of the row. */
        CHECK(outbind_pad_xy(&rt, (uint8_t)(20u - i), &xr, &yr));
        CHECK_EQ(xr, xl);
        CHECK_EQ(yr, yl);
    }
}

/* --------------------------------------------------- grounds and rails */

TEST_CASE(the_board_says_which_pads_are_ground_and_which_are_rails)
{
    /*
     * A servo lead has three wires and the catalogue describes one. These
     * are the other two, and a pad an operator gets wrong here puts five
     * volts where the return should be.
     */
    const outbind_pad_t *pads = outbind_pads(BOARD);
    const uint8_t n = outbind_pad_count(BOARD);
    if (pads == NULL || n == 0u) {
        T_FAIL("the board describes no pads");
        return;
    }

    unsigned grounds = 0, rails = 0;
    int16_t last = -1;
    for (uint8_t i = 0; i < n; ++i) {
        if (pads[i].pad == 0u || (int16_t)pads[i].pad <= last) {
            T_FAIL("pad %u is out of order", pads[i].pad);
        }
        last = (int16_t)pads[i].pad;
        /* A pad is a pin or it is one of these, never both. */
        for (uint8_t k = 0; k < outbind_pin_count(BOARD); ++k) {
            if (outbind_pins(BOARD)[k].pad == pads[i].pad) {
                T_FAIL("pad %u is both a pin and a %u", pads[i].pad,
                       pads[i].kind);
            }
        }
        if (pads[i].kind == LINK_PAD_GROUND) {
            ++grounds;
            CHECK_EQ(pads[i].decivolts, 0);   /* a ground is 0V, not unknown */
        } else if (pads[i].kind == LINK_PAD_POWER) {
            ++rails;
        }
    }
    CHECK_EQ(grounds, 8);                     /* the Pico form factor's eight */
    CHECK(rails >= 2);

    /* The two an operator reaches for, at the voltages printed on the board. */
    bool five = false, three = false, unfixed = false;
    for (uint8_t i = 0; i < n; ++i) {
        if (pads[i].kind != LINK_PAD_POWER) { continue; }
        if (pads[i].decivolts == 50u) { five = true; }
        if (pads[i].decivolts == 33u) { three = true; }
        /* VSYS is an input and follows whatever feeds it, so it carries no
         * number rather than one that is only sometimes true. */
        if (pads[i].decivolts == 0u) { unfixed = true; }
    }
    CHECK(five);
    CHECK(three);
    CHECK(unfixed);
}

TEST_CASE(pads_survive_the_round_trip_through_the_page)
{
    uint16_t regs[LINK_PAD_COUNT];
    outbind_pads_to_regs(outbind_board(BOARD), regs);

    learn_pin_only_board();
    CHECK(outbind_pads(LEARNED) == NULL);
    CHECK(outbind_learn_pads(LEARNED, regs));

    const outbind_pad_t *got = outbind_pads(LEARNED);
    const outbind_pad_t *mine = outbind_pads(BOARD);
    if (got == NULL) { T_FAIL("learned pads are not there"); return; }
    CHECK_EQ(outbind_pad_count(LEARNED), outbind_pad_count(BOARD));
    for (uint8_t i = 0; i < outbind_pad_count(BOARD); ++i) {
        if (got[i].pad != mine[i].pad || got[i].kind != mine[i].kind
            || got[i].decivolts != mine[i].decivolts) {
            T_FAIL("pad %u came back as %u/%u/%u", i, got[i].pad, got[i].kind,
                   got[i].decivolts);
        }
    }

    /* Learning the board again drops them: they belong to the board they
     * came with, as the shape does. */
    learn_pin_only_board();
    CHECK(outbind_pads(LEARNED) == NULL);
    outbind_forget_learned();
}

TEST_CASE(a_pad_list_that_cannot_belong_to_the_board_is_refused)
{
    uint16_t good[LINK_PAD_COUNT];
    outbind_pads_to_regs(outbind_board(BOARD), good);
    learn_pin_only_board();       /* pins on pads 1 and 2 */

    uint16_t r[LINK_PAD_COUNT];
    /* Nothing at all. */
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) { r[i] = 0u; }
    CHECK(!outbind_learn_pads(LEARNED, r));

    /* A pad of zero: pads are numbered from one. */
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) { r[i] = 0u; }
    r[0] = LINK_PAD_OF(0, LINK_PAD_GROUND, 0);
    CHECK(!outbind_learn_pads(LEARNED, r));

    /* Out of order, and the same pad twice. */
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) { r[i] = 0u; }
    r[0] = LINK_PAD_OF(9, LINK_PAD_GROUND, 0);
    r[1] = LINK_PAD_OF(4, LINK_PAD_GROUND, 0);
    CHECK(!outbind_learn_pads(LEARNED, r));
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) { r[i] = 0u; }
    r[0] = LINK_PAD_OF(9, LINK_PAD_GROUND, 0);
    r[1] = LINK_PAD_OF(9, LINK_PAD_POWER, 33);
    CHECK(!outbind_learn_pads(LEARNED, r));

    /*
     * And a pad the catalogue already calls a pin. One pad cannot be both a
     * GPIO and a ground; a page saying so describes another board, and
     * believing it would draw a ground where an output is.
     */
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) { r[i] = 0u; }
    r[0] = LINK_PAD_OF(1, LINK_PAD_GROUND, 0);     /* pad 1 is a pin here */
    CHECK(!outbind_learn_pads(LEARNED, r));

    /* Pads for a board that is not the one here. */
    CHECK(!outbind_learn_pads((uint16_t)(LEARNED + 1u), good));
    CHECK(!outbind_learn_pads(LEARNED, NULL));

    /* None of them took. */
    CHECK(outbind_pads(LEARNED) == NULL);
    outbind_forget_learned();
}

/* ------------------------------------------- which channels carry a role */

/*
 * The mask as the panel takes it: render the selection to the two pages, then
 * read the roles back off them per channel.  Going through the pages is the
 * point -- that is what the far end holds and what the panel reads.
 */
static uint8_t role_mask(const outbind_t *b, out_role_t role)
{
    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    (void)outbind_to_slots(b, slots);
    outbind_to_chan_cfg(b, cc, 1000u, 2000u);
    return outputs_role_channels(slots, cc, role);
}

/*
 * A screen that commands a role has to reach exactly the channels the
 * binding gave that role.  Reaching one more is the defect this pair of
 * masks exists to stop: a servo horn that also commanded a motor's channel
 * would drive an ESC to whatever the horn was showing.
 */
TEST_CASE(the_horn_reaches_the_surfaces_and_never_the_motor)
{
    const uint8_t servo = proto_named("SERVO PWM");
    const uint8_t motor = proto_named("DSHOT600");
    CHECK(servo != 0 && motor != 0);

    /* GP0 is the motor and takes channel 0, the lowest pin first.  GP2 and
     * GP5 are servos and take channels 1 and 2. */
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, motor);
    (void)outbind_toggle(&b, idx(0));
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(2));
    (void)outbind_toggle(&b, idx(5));

    const uint8_t surfaces = role_mask(&b, OUT_ROLE_SURFACE);
    const uint8_t motors   = role_mask(&b, OUT_ROLE_THROTTLE);

    CHECK_EQ(motors,   0x01u);            /* channel 0 alone */
    CHECK_EQ(surfaces, 0x06u);            /* channels 1 and 2 */
    CHECK_EQ(surfaces & motors, 0u);      /* and never both */
}

/* The pins the SERVO screen names are the GPIOs of the surfaces' slots: the
 * motor's pin is not among them, a rebinding moves them, and nothing bound
 * names none. */
TEST_CASE(the_pins_named_are_the_surfaces_pins_and_follow_a_rebinding)
{
    const uint8_t servo = proto_named("SERVO PWM");
    const uint8_t motor = proto_named("DSHOT600");
    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    outbind_t b;

    init(&b);
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(2));
    (void)outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE),
             (uint64_t)1u << 2);

    /* GP2 rebound to GP4. */
    init(&b);
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(4));
    (void)outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE),
             (uint64_t)1u << 4);

    /* The slot's pin at the top of the mask, GP63, and past it, 64. */
    unsigned bound = LINK_OUT_SLOTS;
    for (unsigned sl = 0; sl < LINK_OUT_SLOTS; ++sl) {
        if (slots[sl * LINK_OS_STRIDE + LINK_OS_PIN] == 4u) {
            bound = sl;
        }
    }
    CHECK(bound < LINK_OUT_SLOTS);
    if (bound < LINK_OUT_SLOTS) {
        slots[bound * LINK_OS_STRIDE + LINK_OS_PIN] = 63u;
        CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE),
                 (uint64_t)1u << 63);
        slots[bound * LINK_OS_STRIDE + LINK_OS_PIN] = 64u;
        CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE), 0u);
    }

    /* Two servos and a motor: the motor's pin is not one of them. */
    init(&b);
    outbind_set_proto(&b, motor);
    (void)outbind_toggle(&b, idx(0));
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(2));
    (void)outbind_toggle(&b, idx(5));
    (void)outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE),
             ((uint64_t)1u << 2) | ((uint64_t)1u << 5));
    CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_THROTTLE),
             (uint64_t)1u << 0);

    /* The last slot counts: slot 7 holds a copy of the servo's slot on
     * GP9, and GP9 is in the mask. */
    init(&b);
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(2));
    (void)outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    {
        const size_t last = (size_t)(LINK_OUT_SLOTS - 1u) * LINK_OS_STRIDE;
        for (unsigned sl = 0; sl + 1u < LINK_OUT_SLOTS; ++sl) {
            if (slots[sl * LINK_OS_STRIDE + LINK_OS_PIN] == 2u) {
                memcpy(&slots[last], &slots[sl * LINK_OS_STRIDE],
                       (size_t)LINK_OS_STRIDE * sizeof(slots[0]));
            }
        }
        slots[last + LINK_OS_PIN] = 9u;
        CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE),
                 ((uint64_t)1u << 2) | ((uint64_t)1u << 9));
    }

    /* Nothing bound, and no page. */
    init(&b);
    (void)outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(outputs_role_pins(slots, cc, OUT_ROLE_SURFACE), 0u);
    CHECK_EQ(outputs_role_pins(NULL, cc, OUT_ROLE_SURFACE), 0u);
    CHECK_EQ(outputs_role_pins(slots, NULL, OUT_ROLE_SURFACE), 0u);
}

/*
 * With nothing bound as a surface the horn has nothing to drive, and the
 * answer is no channels rather than channel 0.  Falling back to a channel
 * number is how a screen ends up commanding whatever the operator happened
 * to bind first.
 */
TEST_CASE(a_binding_with_no_surface_gives_the_horn_nothing)
{
    const uint8_t motor = proto_named("DSHOT600");
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, motor);
    (void)outbind_toggle(&b, idx(0));

    CHECK_EQ(role_mask(&b, OUT_ROLE_SURFACE), 0u);
    CHECK_EQ(role_mask(&b, OUT_ROLE_THROTTLE), 0x01u);
}

/* PPM is eight channels on one pin, and all eight carry the entry's role. */
TEST_CASE(one_ppm_pin_puts_every_channel_it_carries_in_the_mask)
{
    const uint8_t ppm = proto_named("PPM");
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, ppm);
    (void)outbind_toggle(&b, idx(0));

    CHECK_EQ(role_mask(&b, OUT_ROLE_SURFACE), 0xFFu);
    CHECK_EQ(role_mask(&b, OUT_ROLE_THROTTLE), 0u);
}

/*
 * The mask, the slots and the roles are three walks over one catalogue, and
 * they have to agree: every channel the mask names is rendered by a slot and
 * carries that role on the page written from the same selection.  Checked
 * against the pages rather than against a second copy of the walk, so a
 * change to the order breaks this rather than passing twice.
 */
TEST_CASE(the_mask_names_the_channels_the_pages_render)
{
    const uint8_t servo = proto_named("SERVO PWM");
    const uint8_t motor = proto_named("MOTOR PWM");
    const uint8_t dshot = proto_named("DSHOT300");

    outbind_t b;
    init(&b);
    outbind_set_proto(&b, dshot);
    (void)outbind_toggle(&b, idx(0));
    outbind_set_proto(&b, servo);
    (void)outbind_toggle(&b, idx(1));
    (void)outbind_toggle(&b, idx(4));
    outbind_set_proto(&b, motor);
    (void)outbind_toggle(&b, idx(6));

    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    const uint8_t used = outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(used, 4u);

    const uint8_t surfaces = role_mask(&b, OUT_ROLE_SURFACE);
    const uint8_t motors   = role_mask(&b, OUT_ROLE_THROTTLE);
    CHECK_EQ(surfaces & motors, 0u);

    for (uint8_t ch = 0; ch < LINK_OUT_CHANNELS; ++ch) {
        const uint8_t bit = (uint8_t)(1u << ch);
        /* Rendered by one of the slots this selection used? */
        bool rendered = false;
        for (uint8_t sl = 0; sl < used; ++sl) {
            const uint16_t *r = &slots[(size_t)sl * LINK_OS_STRIDE];
            const uint8_t first = LINK_OS_FIRST(r[LINK_OS_RANGE]);
            const uint8_t n     = LINK_OS_CHANNELS(r[LINK_OS_RANGE]);
            if (ch >= first && ch < first + n) {
                rendered = true;
            }
        }
        const uint16_t role = cc[(size_t)ch * LINK_CC_STRIDE + LINK_CC_ROLE];
        if ((surfaces & bit) != 0u) {
            CHECK(rendered);
            CHECK_EQ(role, (uint16_t)LINK_CC_ROLE_SURFACE);
        }
        if ((motors & bit) != 0u) {
            CHECK(rendered);
            CHECK_EQ(role, (uint16_t)LINK_CC_ROLE_THROTTLE);
        }
        if (!rendered) {
            CHECK_EQ((uint8_t)((surfaces | motors) & bit), 0u);
        }
    }
}

/*
 * A binding wider than the page stops the mask where it stops the slots.
 *
 * PPM on the lowest pin renders all eight channels, so a pin above it has no
 * channel to render into.  Built by hand and not trimmed, because the walk's
 * own budget is what is under test: a mask that counted a channel no slot
 * renders would send the horn to a channel that reaches no pin.
 */
TEST_CASE(a_binding_wider_than_the_page_stops_the_mask_where_it_stops_the_slots)
{
    const uint8_t ppm   = proto_named("PPM");
    const uint8_t dshot = proto_named("DSHOT600");

    outbind_t b;
    init(&b);
    b.pins[ppm]   = (uint32_t)1u << idx(0);
    b.pins[dshot] = (uint32_t)1u << idx(13);

    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    const uint8_t used = outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(used, 1u);                   /* the PPM pin, and no room after */

    /* Every channel the page renders, and not one more. */
    CHECK_EQ(role_mask(&b, OUT_ROLE_SURFACE), 0xFFu);
    CHECK_EQ(role_mask(&b, OUT_ROLE_THROTTLE), 0u);

    const uint16_t *r = &slots[0];
    CHECK_EQ(LINK_OS_FIRST(r[LINK_OS_RANGE]), 0u);
    CHECK_EQ(LINK_OS_CHANNELS(r[LINK_OS_RANGE]), (uint8_t)LINK_OUT_CHANNELS);
    for (uint8_t ch = 0; ch < LINK_OUT_CHANNELS; ++ch) {
        CHECK_EQ(cc[(size_t)ch * LINK_CC_STRIDE + LINK_CC_ROLE],
                 (uint16_t)LINK_CC_ROLE_SURFACE);
    }
}

/*
 * A slot whose channels do not agree is read channel by channel.
 *
 * outbind_from_slots() takes a slot's role from its first channel and lets the
 * rest differ, so a binding cannot answer this: an eight-channel PPM slot
 * whose channel 0 is a surface would put all eight in the surfaces' mask,
 * throttles included, and a servo horn would command a motor to where a
 * surface rests. The pages are read per channel so it cannot.
 */
TEST_CASE(a_slot_whose_channels_disagree_is_read_one_channel_at_a_time)
{
    outbind_t b;
    init(&b);
    outbind_set_proto(&b, proto_named("PPM"));
    (void)outbind_toggle(&b, idx(0));

    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    CHECK_EQ(outbind_to_slots(&b, slots), 1u);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);

    /* One slot, eight channels, every one a surface as this end writes it. */
    CHECK_EQ(outputs_role_channels(slots, cc, OUT_ROLE_SURFACE), 0xFFu);

    /* Now the page says channel 1 is a throttle, which nothing here writes
     * but the far end can be holding -- from an older build, or from a
     * restored store. The mask must follow the page, not the slot. */
    cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE] = (uint16_t)LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(outputs_role_channels(slots, cc, OUT_ROLE_SURFACE), 0xFDu);
    CHECK_EQ(outputs_role_channels(slots, cc, OUT_ROLE_THROTTLE), 0x02u);

    /* And read back into a binding, the same page collapses to one role --
     * which is exactly why the mask does not come from a binding. */
    outbind_t back;
    CHECK(outbind_from_slots(&back, BOARD, slots, cc));
    CHECK_EQ(back.proto, proto_named("PPM"));
}

/* A binding that names no board describes no wiring, so it carries no
 * channels rather than the channels of whatever board was last asked. */
TEST_CASE(a_mask_without_a_board_is_empty_rather_than_guessed)
{
    outbind_t b;
    outbind_init(&b);          /* OUTBIND_BOARD_UNKNOWN */
    CHECK_EQ(role_mask(&b, OUT_ROLE_SURFACE), 0u);
    CHECK_EQ(outputs_role_channels(NULL, NULL, OUT_ROLE_SURFACE), 0u);
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_chosen(NULL), 0);
    CHECK_EQ(outbind_wire_proto(NULL), 0);
    CHECK(!outbind_toggle(NULL, 0));
    CHECK(!outbind_can_add(NULL, 0));
    outbind_init(NULL);
    outbind_set_board(NULL, 1);
    outbind_set_proto(NULL, 1);
    CHECK_EQ(outbind_to_slots(NULL, regs), 0);
    CHECK_EQ(outbind_to_slots(NULL, NULL), 0);
    outbind_to_chan_cfg(NULL, NULL, 1000u, 2000u);
    outbind_t b;
    CHECK(!outbind_from_slots(NULL, BOARD, regs, NULL));
    CHECK(!outbind_from_slots(&b, BOARD, NULL, NULL));
}

/*
 * The slice rule against every programming port, as the IOmcu's
 * prog_port_slots_check() applies it: GP28 shares slice 6 with GP13 (port
 * 1) and GP27 slice 5 with GP26 (port 2, say).  A port without a pin, or
 * none at all, is no clash; the first port that clashes is named.
 */
TEST_CASE(the_pwm_clash_checks_every_programming_port)
{
    outbind_t b;
    uint8_t with = 0u;
    init(&b);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    const uint8_t ports[4] = { 13u, 26u, OUTBIND_NO_GPIO, 29u };

    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(27), ports, 4u, &with),
             OUTBIND_CLASH_PROG_SLICE);
    CHECK_EQ(with, 26u);
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(28), ports, 4u, &with),
             OUTBIND_CLASH_PROG_SLICE);
    CHECK_EQ(with, 13u);
    /* Port 2 alone counted: GP27 is free beside port 1 only. */
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(27), ports, 1u, NULL),
             OUTBIND_CLASH_NONE);
    /* A port's own pin is the port's; no ports, no slice clash. */
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(26), ports, 4u, NULL),
             OUTBIND_CLASH_NONE);
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(27), NULL, 4u, &with),
             OUTBIND_CLASH_NONE);
    CHECK_EQ(with, OUTBIND_NO_GPIO);
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(27), ports, 0u, NULL),
             OUTBIND_CLASH_NONE);
    /* The compare rule still applies after the ports. */
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK_EQ(outbind_pwm_clash_ports(&b, idx(16), ports, 4u, &with),
             OUTBIND_CLASH_COMPARE);
    CHECK_EQ(with, 0u);
    /* The one-port form is the same question about one port. */
    for (uint8_t i = 0; i < 29u; ++i) {
        const uint8_t k = idx(i);
        if (k >= outbind_pin_count(b.board)) {
            continue;
        }
        CHECK_EQ(outbind_pwm_clash(&b, k, 13u, NULL),
                 outbind_pwm_clash_ports(&b, k, ports, 1u, NULL));
    }
}

int main(void)
{
    /* The IOmcu reports S.BUS output: its two entries are in the list. */
    outbind_set_sbus(true);
    RUN(the_catalogue_is_the_header_and_nothing_else);
    RUN(a_pwm_pin_on_a_bound_pins_compare_register_is_not_offered);
    RUN(the_pwm_clash_names_the_rule_and_the_pin);
    RUN(the_pwm_clash_checks_every_programming_port);
    RUN(the_reserved_set_holds_every_pin_the_header_does_not_offer);
    RUN(every_held_pin_of_every_board_has_its_kind_of_holder);
    RUN(an_output_is_refused_on_each_pin_the_module_keeps_or_lacks);
    RUN(the_pad_numbers_match_the_ones_printed_on_the_board);
    RUN(a_reserved_pin_cannot_be_chosen);
    RUN(nothing_can_be_chosen_while_the_protocol_is_off);
    RUN(a_pin_can_always_be_taken_back);
    RUN(ppm_takes_one_pin_and_pwm_takes_the_bank);
    RUN(switching_protocol_changes_which_set_is_edited);
    RUN(the_slots_and_the_channels_are_one_budget_for_every_protocol);
    RUN(each_pin_becomes_one_slot_in_pin_order);
    RUN(a_page_written_from_a_selection_carries_nothing_from_the_last_one);
    RUN(ppm_claims_the_whole_channel_range_on_its_one_pin);
    RUN(the_two_dshot_drivers_are_told_apart_on_the_wire);
    RUN(a_throttle_protocol_makes_throttles_and_a_pulse_one_makes_surfaces);
    RUN(the_esc_endpoints_reach_the_motor_and_not_the_servo_beside_it);
    RUN(endpoints_the_page_would_refuse_are_ignored_rather_than_written);
    RUN(what_this_writes_is_what_the_bank_accepts);
    RUN(the_s_bus_entries_are_one_pin_of_eight_channels_offered_by_capability);
    RUN(a_selection_survives_the_round_trip_through_the_page);
    RUN(two_protocols_at_once_are_the_ordinary_case);
    RUN(a_slot_naming_a_channel_off_the_page_does_not_read_past_the_roles);
    RUN(a_motor_and_a_servo_on_the_same_pulse_read_back_apart);
    RUN(a_mixed_page_keeps_each_slot_on_its_own_entry);
    RUN(without_the_roles_a_pulse_slot_reads_as_the_first_entry);
    RUN(the_throttles_protocol_is_read_from_the_pages);
    RUN(an_empty_page_reads_back_as_nothing_configured);
    RUN(a_page_this_screen_cannot_describe_is_refused_rather_than_guessed);
    RUN(a_reserved_pin_on_the_page_is_refused_on_the_way_back);
    RUN(a_pin_wider_than_a_pin_is_refused_before_it_is_narrowed);
    RUN(a_page_that_does_not_render_back_to_itself_is_refused);
    RUN(a_board_this_build_does_not_know_offers_nothing);
    RUN(an_unknown_board_reserves_every_pin_rather_than_none);
    RUN(changing_board_drops_the_selection);
    RUN(a_page_is_read_against_the_board_that_sent_it);
    RUN(every_board_in_the_table_is_answerable);
    RUN(nothing_can_be_chosen_on_a_board_that_is_soldered);
    RUN(a_soldered_board_refuses_both_directions);
    RUN(a_bit_above_the_board_cannot_survive);
    RUN(a_board_can_describe_itself_and_read_back_the_same);
    RUN(a_board_this_build_describes_is_not_the_wires_to_redescribe);
    RUN(a_catalogue_that_cannot_be_a_board_is_refused_whole);
    RUN(a_catalogue_that_is_refused_leaves_the_last_one_whole);
    RUN(every_hold_the_page_can_carry_says_what_has_the_pin);
    RUN(rendering_a_catalogue_is_refused_rather_than_dereferenced);
    RUN(a_pad_of_zero_ends_the_catalogue);
    RUN(the_pico_shape_places_its_pads_where_the_board_has_them);
    RUN(a_shape_survives_the_round_trip_through_the_page);
    RUN(a_shape_that_cannot_be_a_board_is_refused);
    RUN(a_shape_must_place_every_pad_the_catalogue_named);
    RUN(a_pad_the_shape_does_not_place_is_refused);
    RUN(a_corner_on_the_right_numbers_the_row_the_other_way);
    RUN(the_row_sits_in_the_same_place_whichever_end_it_is_numbered_from);
    RUN(the_board_says_which_pads_are_ground_and_which_are_rails);
    RUN(pads_survive_the_round_trip_through_the_page);
    RUN(a_pad_list_that_cannot_belong_to_the_board_is_refused);
    RUN(the_horn_reaches_the_surfaces_and_never_the_motor);
    RUN(a_binding_with_no_surface_gives_the_horn_nothing);
    RUN(the_pins_named_are_the_surfaces_pins_and_follow_a_rebinding);
    RUN(one_ppm_pin_puts_every_channel_it_carries_in_the_mask);
    RUN(the_mask_names_the_channels_the_pages_render);
    RUN(a_binding_wider_than_the_page_stops_the_mask_where_it_stops_the_slots);
    RUN(a_slot_whose_channels_disagree_is_read_one_channel_at_a_time);
    RUN(a_mask_without_a_board_is_empty_rather_than_guessed);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    return test_summary("outbind");
}
