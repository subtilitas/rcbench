/**
 * @file
 * @brief COPY S.BUS in the binding: a PWM pin that carries one channel of the
 *         S.BUS line.
 *
 * The entry is offered beside an S.BUS pin only; each copy pin has a channel 1
 * to 8 that no other copy has; the OUTPUTS page carries it as a PWM slot of
 * one channel inside the S.BUS slot's run, which the bank accepts; the page
 * reads back to the same binding; copies go with the line.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_outputs.h"
#include "out_bind.h"
#include "out_bind_take.h"
#include "outputs.h"
#include "outputs_pages.h"

#define BOARD ((uint16_t)OUTBIND_BOARD_PICO_HEADER)

static uint8_t idx(uint8_t gpio) { return outbind_index_of(BOARD, gpio); }

/* An S.BUS line on GP0, the capability reported, COPY S.BUS selected. */
static void line(outbind_t *b)
{
    outbind_set_sbus(true);
    outbind_init(b);
    outbind_set_board(b, BOARD);
    outbind_set_proto(b, OUTBIND_PROTO_SBUS);
    CHECK(outbind_toggle(b, idx(0)));
    outbind_set_proto(b, OUTBIND_PROTO_COPY);
}

static const uint16_t *slot_of(const uint16_t *regs, uint8_t gpio)
{
    for (unsigned s = 0; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &regs[s * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] != (uint16_t)LINK_DRIVER_NONE
            && r[LINK_OS_PIN] == gpio) {
            return r;
        }
    }
    return NULL;
}

TEST_CASE(the_entry_is_the_last_one_and_a_pwm_pin_that_renders_no_channel)
{
    const outbind_proto_t *p = &outbind_protos()[OUTBIND_PROTO_COPY];
    CHECK_STR_EQ(p->name, "COPY S.BUS");
    CHECK_EQ((int)p->driver, (int)OUT_DRIVER_PWM);
    CHECK_EQ(p->rate, 50u);
    CHECK_EQ(p->channels, 0u);
    CHECK_EQ(p->max_pins, 7u);
    CHECK_EQ(OUTBIND_PROTO_COPY + 1u, OUTBIND_PROTOS);
}

TEST_CASE(it_is_offered_beside_an_s_bus_pin_only)
{
    outbind_t b;
    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    CHECK(!outbind_proto_offered_in(&b, OUTBIND_PROTO_COPY));
    CHECK(outbind_proto_offered_in(&b, OUTBIND_PROTO_SBUS));
    CHECK(!outbind_proto_offered_in(NULL, OUTBIND_PROTO_COPY));
    line(&b);
    CHECK(outbind_proto_offered_in(&b, OUTBIND_PROTO_COPY));
    CHECK(!outbind_proto_offered_in(&b, OUTBIND_PROTOS));
    /* An IOmcu without S.BUS offers neither. */
    outbind_set_sbus(false);
    CHECK(!outbind_proto_offered_in(&b, OUTBIND_PROTO_COPY));
    outbind_set_sbus(true);
    /* No S.BUS pin: no pin can be added to COPY S.BUS. */
    outbind_t none;
    outbind_init(&none);
    outbind_set_board(&none, BOARD);
    none.proto = OUTBIND_PROTO_COPY;
    CHECK(!outbind_can_add(&none, idx(1)));
    CHECK(!outbind_toggle(&none, idx(1)));
    CHECK(outbind_can_add(&b, idx(1)));
}

TEST_CASE(a_new_copy_takes_the_lowest_free_channel_and_a_channel_has_one_pin)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(2)));
    CHECK(outbind_toggle(&b, idx(4)));
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 1u);
    CHECK_EQ(outbind_copy_ch(&b, idx(2)), 2u);
    CHECK_EQ(outbind_copy_ch(&b, idx(4)), 3u);
    CHECK_EQ(outbind_copy_ch(&b, idx(0)), 0u);      /* the line itself */
    CHECK_EQ(outbind_copy_user(&b, 2u), idx(2));
    CHECK_EQ(outbind_copy_user(&b, 4u), (uint8_t)OUTBIND_PINS);
    /* A channel another pin copies is refused; a free one is taken. */
    CHECK(!outbind_set_copy_ch(&b, idx(4), 1u));
    CHECK_EQ(outbind_copy_ch(&b, idx(4)), 3u);
    CHECK(outbind_set_copy_ch(&b, idx(4), 8u));
    CHECK(outbind_set_copy_ch(&b, idx(4), 8u));     /* its own: no change */
    CHECK_EQ(outbind_copy_ch(&b, idx(4)), 8u);
    /* Out of range, not a copy pin, no such pin. */
    CHECK(!outbind_set_copy_ch(&b, idx(4), 0u));
    CHECK(!outbind_set_copy_ch(&b, idx(4), 9u));
    CHECK(!outbind_set_copy_ch(&b, idx(0), 4u));
    CHECK(!outbind_set_copy_ch(&b, (uint8_t)OUTBIND_PINS, 4u));
    CHECK(!outbind_set_copy_ch(NULL, idx(4), 4u));
    /* Unticking frees the channel for the next one. */
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 0u);
    CHECK(outbind_toggle(&b, idx(5)));
    CHECK_EQ(outbind_copy_ch(&b, idx(5)), 1u);
}

TEST_CASE(the_line_and_seven_copies_fill_the_page_and_no_more)
{
    outbind_t b;
    line(&b);
    static const uint8_t pins[7] = { 1u, 2u, 4u, 5u, 6u, 7u, 13u };
    for (uint8_t k = 0; k < 7u; ++k) {
        CHECK(outbind_toggle(&b, idx(pins[k])));
    }
    CHECK_EQ(outbind_chosen_total(&b), 8u);
    CHECK_EQ(outbind_channels_used(&b), 8u);   /* the line's, no copy's */
    CHECK(!outbind_can_add(&b, idx(14)));
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 8u);
    for (uint8_t k = 0; k < 7u; ++k) {
        CHECK_EQ(outbind_copy_ch(&b, idx(pins[k])), k + 1u);
    }
}

TEST_CASE(the_page_carries_each_copy_inside_the_run_and_the_bank_takes_it)
{
    for (uint8_t ch = 1; ch <= OUTBIND_COPY_CHANNELS; ++ch) {
        outbind_t b;
        line(&b);
        CHECK(outbind_toggle(&b, idx(5)));
        CHECK(outbind_set_copy_ch(&b, idx(5), ch));
        uint16_t regs[LINK_OS_COUNT];
        CHECK_EQ(outbind_to_slots(&b, regs), 2u);
        const uint16_t *bus = slot_of(regs, 0u);
        const uint16_t *cp = slot_of(regs, 5u);
        CHECK(bus != NULL && cp != NULL);
        CHECK_EQ(bus[LINK_OS_DRIVER], (uint16_t)LINK_DRIVER_SBUS);
        CHECK_EQ(LINK_OS_CHANNELS(bus[LINK_OS_RANGE]), 8u);
        CHECK_EQ(cp[LINK_OS_DRIVER], (uint16_t)LINK_DRIVER_PWM);
        CHECK_EQ(cp[LINK_OS_RATE_HZ], 50u);
        CHECK_EQ(LINK_OS_CHANNELS(cp[LINK_OS_RANGE]), 1u);
        CHECK_EQ(LINK_OS_FIRST(cp[LINK_OS_RANGE]),
                 LINK_OS_FIRST(bus[LINK_OS_RANGE]) + ch - 1u);

        /* The bank takes both slots, in either order. */
        for (int order = 0; order < 2; ++order) {
            outputs_t o;
            outputs_init(&o, 0u);
            const uint16_t *first = order ? cp : bus;
            const uint16_t *second = order ? bus : cp;
            const uint16_t *two[2] = { first, second };
            for (unsigned k = 0; k < 2u; ++k) {
                out_slot_t s = {
                    .driver = (two[k][LINK_OS_DRIVER]
                               == (uint16_t)LINK_DRIVER_SBUS)
                                  ? OUT_DRIVER_SBUS : OUT_DRIVER_PWM,
                    .first_channel = LINK_OS_FIRST(two[k][LINK_OS_RANGE]),
                    .channels = LINK_OS_CHANNELS(two[k][LINK_OS_RANGE]),
                    .pin = (uint8_t)two[k][LINK_OS_PIN],
                    .rate_hz = two[k][LINK_OS_RATE_HZ],
                };
                CHECK(outputs_configure(&o, (uint8_t)k, &s));
            }
        }

        /* And reads back to the same binding. */
        outbind_t back;
        uint16_t cc[LINK_CC_COUNT];
        outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
        CHECK(outbind_from_slots(&back, BOARD, regs, cc));
        CHECK(memcmp(back.pins, b.pins, sizeof(b.pins)) == 0);
        CHECK(memcmp(back.copy_ch, b.copy_ch, sizeof(b.copy_ch)) == 0);
        CHECK_EQ(back.proto, OUTBIND_PROTO_SBUS);
    }
}

TEST_CASE(a_copy_before_the_line_in_pin_order_still_names_the_lines_channel)
{
    outbind_t b;
    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    CHECK(outbind_toggle(&b, idx(6)));              /* the line on GP6 */
    outbind_set_proto(&b, OUTBIND_PROTO_COPY);
    CHECK(outbind_toggle(&b, idx(2)));              /* copy before it */
    CHECK(outbind_set_copy_ch(&b, idx(2), 5u));
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 2u);
    CHECK_EQ(outbind_sbus_first(&b), 0u);
    CHECK_EQ(regs[LINK_OS_RANGE], LINK_OS_RANGE_OF(4u, 1u));
    CHECK_EQ(regs[LINK_OS_PIN], 2u);
    outbind_t back;
    CHECK(outbind_from_slots(&back, BOARD, regs, NULL));
    CHECK_EQ(outbind_copy_ch(&back, idx(2)), 5u);
    CHECK_EQ(outbind_sbus_first(NULL), 0xFFu);
}

TEST_CASE(copies_go_with_the_line)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(2)));
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    CHECK(outbind_toggle(&b, idx(0)));              /* the line off */
    CHECK_EQ(b.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 0u);
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 0u);
    /* A selection that arrives with copies and no line is trimmed. */
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    b.pins[OUTBIND_PROTO_SBUS] = 0u;
    outbind_trim(&b);
    CHECK_EQ(b.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(b.proto, 0u);
}

TEST_CASE(trim_repairs_the_channels_of_a_selection_that_arrived)
{
    outbind_t b;
    line(&b);
    b.pins[OUTBIND_PROTO_COPY] = (1u << idx(1)) | (1u << idx(2))
                                 | (1u << idx(4));
    b.copy_ch[idx(1)] = 4u;
    b.copy_ch[idx(2)] = 4u;                 /* twice */
    b.copy_ch[idx(4)] = 99u;                /* out of range */
    b.copy_ch[idx(7)] = 6u;                 /* not a copy pin */
    outbind_trim(&b);
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 4u);
    CHECK_EQ(outbind_copy_ch(&b, idx(2)), 1u);
    CHECK_EQ(outbind_copy_ch(&b, idx(4)), 2u);
    CHECK_EQ(b.copy_ch[idx(7)], 0u);
    outbind_copy_settle(NULL);
}

TEST_CASE(a_page_with_two_copies_of_one_channel_or_a_copy_outside_the_run)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(2)));
    uint16_t regs[LINK_OS_COUNT];
    (void)outbind_to_slots(&b, regs);
    outbind_t back;
    CHECK(outbind_from_slots(&back, BOARD, regs, NULL));
    /* Both copies on channel 1. */
    uint16_t two[LINK_OS_COUNT];
    memcpy(two, regs, sizeof(two));
    two[2 * LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 1u);
    CHECK(!outbind_from_slots(&back, BOARD, two, NULL));
    CHECK_EQ(outbind_chosen_total(&back), 0u);
    /* A copy at another rate is a page this screen cannot describe. */
    memcpy(two, regs, sizeof(two));
    two[LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 300u;
    CHECK(!outbind_from_slots(&back, BOARD, two, NULL));
    /* A PWM slot of one channel with no S.BUS slot is a plain servo. */
    memset(two, 0, sizeof(two));
    outbind_t plain;
    outbind_init(&plain);
    outbind_set_board(&plain, BOARD);
    outbind_set_proto(&plain, 1u);
    CHECK(outbind_toggle(&plain, idx(1)));
    (void)outbind_to_slots(&plain, two);
    CHECK(outbind_from_slots(&back, BOARD, two, NULL));
    CHECK_EQ(back.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(back.pins[1], 1u << idx(1));
}

TEST_CASE(the_copy_is_the_lines_own_for_the_servo_target)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    uint16_t regs[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    (void)outbind_to_slots(&b, regs);
    outbind_to_chan_cfg(&b, cc, 1000u, 2000u);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_SURFACE),
             (uint8_t)OUTBIND_PROTO_SBUS);
    CHECK_EQ(outbind_role_proto(regs, cc, OUT_ROLE_THROTTLE), 0u);
    /* No role is written for a copy's channel beyond the line's. */
    for (unsigned c = 0; c < 8u; ++c) {
        CHECK_EQ(cc[c * LINK_CC_STRIDE + LINK_CC_ROLE],
                 (uint16_t)LINK_CC_ROLE_SURFACE);
    }
}

TEST_CASE(copy_s_bus_takes_no_pin_without_the_line_and_the_line_takes_its_copies)
{
    static const outbind_take_ctx_t read = { .read = true };
    outbind_t b, after;
    line(&b);
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    /* The line cannot move to COPY S.BUS: nothing would be left to copy. */
    CHECK_EQ(outbind_take_check(&b, idx(0), OUTBIND_PROTO_COPY, &read, &after,
                                NULL), OUTBIND_TAKE_NO_BUS);
    CHECK_EQ(after.pins[OUTBIND_PROTO_SBUS], b.pins[OUTBIND_PROTO_SBUS]);
    /* A servo pin, with no line at all: refused too. */
    outbind_t plain;
    outbind_init(&plain);
    outbind_set_board(&plain, BOARD);
    outbind_set_proto(&plain, 1u);
    CHECK(outbind_toggle(&plain, idx(2)));
    CHECK_EQ(outbind_take_check(&plain, idx(2), OUTBIND_PROTO_COPY, &read,
                                &after, NULL), OUTBIND_TAKE_NO_BUS);
    /* The line moves to PPM: its copies go with it. */
    outbind_t both;
    line(&both);
    CHECK(outbind_toggle(&both, idx(4)));
    CHECK_EQ(outbind_take_check(&both, idx(0), 3u, &read, &after, NULL),
             OUTBIND_TAKE_OK);
    CHECK_EQ(after.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(outbind_copy_ch(&after, idx(4)), 0u);
    CHECK_EQ(after.pins[3], 1u << idx(0));
}

/* GP0 and GP16 share a compare register: a copy on GP16 beside the line on
 * GP0 is gone once GP0 moves to SERVO PWM, so it is no clash. */
TEST_CASE(the_copies_of_a_line_that_moves_away_are_no_clash_for_its_pin)
{
    static const outbind_take_ctx_t read = { .read = true };
    outbind_t b, after;
    line(&b);
    CHECK(outbind_toggle(&b, idx(16)));
    CHECK_EQ(outbind_take_check(&b, idx(0), 1u, &read, &after, NULL),
             OUTBIND_TAKE_OK);
    CHECK_EQ(after.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(after.copy_ch[idx(16)], 0u);
    CHECK_EQ(after.pins[1], 1u << idx(0));
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&after, regs), 1u);
}

/* The line changing from S.BUS to S.BUS FAST keeps its copies and channels. */
TEST_CASE(the_line_switching_between_s_bus_and_s_bus_fast_keeps_its_copies)
{
    static const outbind_take_ctx_t read = { .read = true };
    outbind_t b, after;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK(outbind_toggle(&b, idx(2)));
    CHECK(outbind_set_copy_ch(&b, idx(2), 6u));
    CHECK_EQ(outbind_take_check(&b, idx(0), OUTBIND_PROTO_SBUS + 1u, &read,
                                &after, NULL), OUTBIND_TAKE_OK);
    CHECK_EQ(after.pins[OUTBIND_PROTO_SBUS], 0u);
    CHECK_EQ(after.pins[OUTBIND_PROTO_SBUS + 1u], 1u << idx(0));
    CHECK_EQ(outbind_copy_ch(&after, idx(1)), 1u);
    CHECK_EQ(outbind_copy_ch(&after, idx(2)), 6u);
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&after, regs), 3u);
}

TEST_CASE(other_boards_and_null_arguments)
{
    outbind_t b;
    line(&b);
    outbind_set_board(&b, (uint16_t)OUTBIND_BOARD_UNKNOWN);
    CHECK_EQ(b.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK(!outbind_has_sbus(&b));
    CHECK(!outbind_has_sbus(NULL));
    CHECK_EQ(outbind_copy_ch(NULL, 0u), 0u);
    CHECK_EQ(outbind_copy_user(NULL, 1u), (uint8_t)OUTBIND_PINS);
    uint8_t first, count;
    CHECK(!outbind_page_sbus_run(NULL, &first, &count));
}

/* The accessors on arguments no screen passes. */
TEST_CASE(the_accessors_refuse_what_is_out_of_range)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    CHECK_EQ(outbind_copy_ch(&b, (uint8_t)OUTBIND_PINS), 0u);
    CHECK_EQ(outbind_copy_ch(&b, idx(7)), 0u);          /* not a copy pin */
    b.copy_ch[idx(1)] = 9u;                             /* past channel 8 */
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 0u);
    b.copy_ch[idx(1)] = 0u;
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 0u);
    b.copy_ch[idx(1)] = 8u;
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 8u);
    CHECK_EQ(outbind_copy_user(&b, 8u), idx(1));
    CHECK_EQ(outbind_copy_user(&b, 0u), (uint8_t)OUTBIND_PINS);
    CHECK_EQ(outbind_copy_user(&b, 3u), (uint8_t)OUTBIND_PINS);
    CHECK(!outbind_set_copy_ch(NULL, idx(1), 2u));
    CHECK(!outbind_set_copy_ch(&b, (uint8_t)OUTBIND_PINS, 2u));
    CHECK(!outbind_set_copy_ch(&b, idx(1), 0u));
    CHECK(!outbind_set_copy_ch(&b, idx(1), 9u));
    CHECK(!outbind_set_copy_ch(&b, idx(7), 2u));        /* not a copy pin */
    CHECK(outbind_set_copy_ch(&b, idx(1), 8u));         /* its own channel */
    CHECK_EQ(outbind_copy_ch(&b, idx(1)), 8u);
}

/* The bits set by hand, as a selection that arrived from outside carries
 * them: more copies than channels, one channel twice, a copy without a line. */
TEST_CASE(settle_gives_each_pin_a_channel_and_drops_the_ninth)
{
    outbind_t b;
    line(&b);
    static const uint8_t gp[9] = { 1, 2, 4, 5, 6, 7, 13, 14, 15 };
    for (unsigned i = 0; i < 9u; ++i) {
        b.pins[OUTBIND_PROTO_COPY] |= 1u << idx(gp[i]);
        b.copy_ch[idx(gp[i])] = 0u;
    }
    outbind_copy_settle(&b);
    unsigned kept = 0u;
    uint16_t seen = 0u;
    for (unsigned i = 0; i < 9u; ++i) {
        const uint8_t ch = outbind_copy_ch(&b, idx(gp[i]));
        if (ch != 0u) {
            ++kept;
            CHECK_EQ(seen & (1u << ch), 0u);
            seen |= (uint16_t)(1u << ch);
        }
    }
    CHECK_EQ(kept, 8u);                                 /* the ninth is gone */
    CHECK_EQ(b.pins[OUTBIND_PROTO_COPY] & (1u << idx(gp[8])), 0u);
    CHECK_EQ(b.copy_ch[idx(gp[8])], 0u);

    outbind_t d;
    line(&d);
    CHECK(outbind_toggle(&d, idx(1)));
    CHECK(outbind_toggle(&d, idx(2)));
    d.copy_ch[idx(1)] = 3u;
    d.copy_ch[idx(2)] = 3u;                             /* the same twice */
    outbind_copy_settle(&d);
    CHECK_EQ(outbind_copy_ch(&d, idx(1)), 3u);          /* the first keeps it */
    CHECK_EQ(outbind_copy_ch(&d, idx(2)), 1u);          /* the next free one */

    d.pins[OUTBIND_PROTO_SBUS] = 0u;                    /* no line: no copy */
    outbind_copy_settle(&d);
    CHECK_EQ(d.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(d.copy_ch[idx(1)], 0u);
    outbind_copy_settle(NULL);
}

/* S.BUS FAST names the line's first channel as S.BUS does; a PWM pin that
 * stands before the line in pin order is counted in front of it; a line on a
 * pin the board has no cell for is no line. */
TEST_CASE(the_lines_first_channel_counts_what_stands_before_it)
{
    outbind_t b;
    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    b.pins[OUTBIND_PROTO_SBUS + 1u] = 1u << idx(6);     /* S.BUS FAST on GP6 */
    CHECK_EQ(outbind_sbus_first(&b), 0u);
    b.pins[1] = 1u << idx(2);                           /* a PWM pin on GP2 */
    CHECK_EQ(outbind_sbus_first(&b), 1u);
    outbind_t u;
    outbind_init(&u);
    outbind_set_board(&u, (uint16_t)OUTBIND_BOARD_UNKNOWN);
    u.pins[OUTBIND_PROTO_SBUS] = 1u;
    CHECK(outbind_has_sbus(&u));
    CHECK_EQ(outbind_sbus_first(&u), 0xFFu);
}

/* A copy pin the line does not support, or with no channel, makes no slot. */
TEST_CASE(a_copy_pin_without_a_line_or_a_channel_makes_no_slot)
{
    outbind_t b;
    line(&b);
    CHECK(outbind_toggle(&b, idx(1)));
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&b, regs), 2u);
    b.copy_ch[idx(1)] = 0u;
    CHECK_EQ(outbind_to_slots(&b, regs), 1u);           /* the line only */
    b.copy_ch[idx(1)] = 4u;
    b.pins[OUTBIND_PROTO_SBUS] = 0u;
    CHECK_EQ(outbind_to_slots(&b, regs), 0u);
}

TEST_CASE(a_slot_is_a_copy_inside_the_lines_run_and_as_a_pwm_slot_of_one)
{
    uint16_t r[LINK_OS_STRIDE];
    memset(r, 0, sizeof(r));
    r[LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_PWM;
    r[LINK_OS_RANGE]  = LINK_OS_RANGE_OF(3u, 1u);
    CHECK(outbind_slot_is_copy(r, 2u, 4u));             /* 2..5 holds 3 */
    CHECK(outbind_slot_is_copy(r, 3u, 1u));             /* the run's first */
    CHECK(outbind_slot_is_copy(r, 0u, 4u));             /* its last */
    CHECK(!outbind_slot_is_copy(r, 4u, 4u));            /* below the run */
    CHECK(!outbind_slot_is_copy(r, 0u, 3u));            /* at its end */
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(3u, 2u);
    CHECK(!outbind_slot_is_copy(r, 2u, 4u));            /* two channels */
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(3u, 1u);
    r[LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_SBUS;
    CHECK(!outbind_slot_is_copy(r, 2u, 4u));            /* not PWM */
}

/* A pin another entry holds, taken by COPY S.BUS while the line stays: the
 * verdict is the one any PWM pin gets. */
TEST_CASE(a_held_pin_taken_by_copy_s_bus_beside_the_line_is_ok)
{
    static const outbind_take_ctx_t read = { .read = true };
    bool found = false;
    for (uint8_t proto = 1u; proto < OUTBIND_PROTO_COPY; ++proto) {
        if (proto == OUTBIND_PROTO_SBUS || proto == OUTBIND_PROTO_SBUS + 1u) {
            continue;
        }
        outbind_t b, after;
        line(&b);
        b.pins[proto] |= 1u << idx(7);
        const outbind_take_t v = outbind_take_check(&b, idx(7),
            OUTBIND_PROTO_COPY, &read, &after, NULL);
        if (v == OUTBIND_TAKE_OK) {
            found = true;
            CHECK(after.proto == OUTBIND_PROTO_COPY);
            CHECK_EQ(after.pins[proto] & (1u << idx(7)), 0u);
            break;
        }
    }
    CHECK(found);
}

int main(void)
{
    RUN(the_entry_is_the_last_one_and_a_pwm_pin_that_renders_no_channel);
    RUN(it_is_offered_beside_an_s_bus_pin_only);
    RUN(a_new_copy_takes_the_lowest_free_channel_and_a_channel_has_one_pin);
    RUN(the_line_and_seven_copies_fill_the_page_and_no_more);
    RUN(the_page_carries_each_copy_inside_the_run_and_the_bank_takes_it);
    RUN(a_copy_before_the_line_in_pin_order_still_names_the_lines_channel);
    RUN(copies_go_with_the_line);
    RUN(trim_repairs_the_channels_of_a_selection_that_arrived);
    RUN(a_page_with_two_copies_of_one_channel_or_a_copy_outside_the_run);
    RUN(the_copy_is_the_lines_own_for_the_servo_target);
    RUN(copy_s_bus_takes_no_pin_without_the_line_and_the_line_takes_its_copies);
    RUN(the_copies_of_a_line_that_moves_away_are_no_clash_for_its_pin);
    RUN(the_line_switching_between_s_bus_and_s_bus_fast_keeps_its_copies);
    RUN(other_boards_and_null_arguments);
    RUN(the_accessors_refuse_what_is_out_of_range);
    RUN(settle_gives_each_pin_a_channel_and_drops_the_ninth);
    RUN(the_lines_first_channel_counts_what_stands_before_it);
    RUN(a_copy_pin_without_a_line_or_a_channel_makes_no_slot);
    RUN(a_slot_is_a_copy_inside_the_lines_run_and_as_a_pwm_slot_of_one);
    RUN(a_held_pin_taken_by_copy_s_bus_beside_the_line_is_ok);
    outbind_set_sbus(false);
    return test_summary("out_copy");
}
