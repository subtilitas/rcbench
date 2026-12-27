/**
 * @file test_rbmod_order.c
 * @brief The rbmod carrier's binding, watches and port settings kept by an
 *        image before link 4.48 survive the update on the same pins
 *        (rbmod_order.h).
 *
 * Cases:
 * - four_outputs_kept_in_the_old_order_read_back_on_the_same_pins
 * - gpio_5_4_and_2_kept_in_the_old_order_read_back_on_the_same_pins
 * - a_page_in_position_order_stays_as_it_is
 * - a_page_no_binding_renders_is_left_alone
 * - the_iomcus_watches_and_port_settings_follow_their_pins
 * - the_panels_out_rows_follow_their_leads_once
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "greatest.h"

#include "bind_link.h"
#include "link_pages_outputs.h"
#include "link_pages_sense_map.h"
#include "out_bind.h"
#include "out_store_rec.h"
#include "outputs_pages.h"
#include "prog_port.h"
#include "rbmod_order.h"
#include "settings.h"
#include "settings_sensors.h"
#include "ui_board.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* The carrier's outputs in the order an image before 4.48 rendered them. */
static const uint8_t k_old_out[4] = { 2u, 4u, 5u, 1u };

/* The entry named @p name. */
static uint8_t proto_named(const char *name)
{
    const outbind_proto_t *p = outbind_protos();
    for (uint8_t i = 0; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(p[i].name, name) == 0) {
            return i;
        }
    }
    T_FAIL("no protocol %s", name);
    return 0u;
}

/* @p gpio's catalogue entry on the carrier. */
static uint8_t at(uint8_t gpio) { return outbind_index_of(RBMOD, gpio); }

/* The binding: @p protos[k] on @p gpios[k], 0 for none. */
static void bind(outbind_t *b, const uint8_t *gpios, const char *const *protos,
                 unsigned n)
{
    outbind_init(b);
    outbind_set_board(b, RBMOD);
    for (unsigned k = 0; k < n; ++k) {
        outbind_set_proto(b, proto_named(protos[k]));
        CHECK(outbind_toggle(b, at(gpios[k])));
    }
}

/*
 * The pages an image before 4.48 kept for @p b: its slots in the order
 * GPIO 2, 4, 5, 1, channels counted in that order, each channel's SLEW
 * 100 + its GPIO so a block can be told by its pin.
 */
static void old_pages(const outbind_t *b, uint16_t *slots, uint16_t *cfg)
{
    uint16_t now[LINK_OS_COUNT];
    outbind_to_slots(b, now);
    outbind_to_chan_cfg(b, cfg, 1000u, 2000u);
    uint16_t roles[LINK_CC_COUNT];
    memcpy(roles, cfg, sizeof(roles));
    outputs_slots_defaults(slots);
    unsigned slot = 0u, ch = 0u;
    for (unsigned k = 0; k < 4u; ++k) {
        for (unsigned s = 0; s < LINK_OUT_SLOTS; ++s) {
            const uint16_t *r = &now[s * LINK_OS_STRIDE];
            if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE
                || r[LINK_OS_PIN] != k_old_out[k]) {
                continue;
            }
            const uint8_t first = LINK_OS_FIRST(r[LINK_OS_RANGE]);
            const uint8_t count = LINK_OS_CHANNELS(r[LINK_OS_RANGE]);
            uint16_t *o = &slots[slot * LINK_OS_STRIDE];
            memcpy(o, r, sizeof(uint16_t) * LINK_OS_STRIDE);
            o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, count);
            for (unsigned j = 0; j < count; ++j) {
                memcpy(&cfg[(ch + j) * LINK_CC_STRIDE],
                       &roles[(first + j) * LINK_CC_STRIDE],
                       sizeof(uint16_t) * LINK_CC_STRIDE);
                cfg[(ch + j) * LINK_CC_STRIDE + LINK_CC_SLEW] =
                    (uint16_t)(100u + k_old_out[k]);
            }
            ++slot;
            ch += count;
        }
    }
}

/* What the panel reads from an IOmcu holding @p s: both halves of each
 * page, the second unbound. */
static bind_read_t read_back(const out_store_t *s, bind_reading_t *r)
{
    static uint16_t slots[LINK_OS_ALL];
    static uint16_t cfg[LINK_CC_ALL];
    outputs_slots_defaults(slots);
    outputs_slots_defaults(&slots[LINK_OS_COUNT]);
    outputs_chan_cfg_defaults(cfg);
    outputs_chan_cfg_defaults(&cfg[LINK_CC_COUNT]);
    memcpy(slots, s->slots, sizeof(s->slots));
    memcpy(cfg, s->chan_cfg, sizeof(s->chan_cfg));
    return bind_link_classify(r, RBMOD, slots, cfg);
}

/* The channel the page gives @p gpio, or 0xFF. */
static uint8_t channel_of(const uint16_t *slots, uint8_t gpio)
{
    for (unsigned s = 0; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &slots[s * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] != (uint16_t)LINK_DRIVER_NONE
            && r[LINK_OS_PIN] == gpio) {
            return LINK_OS_FIRST(r[LINK_OS_RANGE]);
        }
    }
    return 0xFFu;
}

/* A kept record of @p b in the order before 4.48, migrated: every pin keeps
 * its protocol and its channel settings, and the panel reads the binding
 * with no error. */
static void survives(const uint8_t *gpios, const char *const *protos,
                     unsigned n)
{
    outbind_t b;
    bind(&b, gpios, protos, n);
    static out_store_t s;
    memset(&s, 0, sizeof(s));
    old_pages(&b, s.slots, s.chan_cfg);
    uint8_t old_ch[4];
    for (unsigned k = 0; k < 4u; ++k) {
        old_ch[k] = channel_of(s.slots, k_old_out[k]);
    }
    /* What the panel reads before the move: refused. */
    bind_reading_t r;
    CHECK_EQ(read_back(&s, &r),
             BIND_READ_ODD);
    /* A watch on each bound lead's old channel. */
    for (unsigned k = 0; k < 4u; ++k) {
        s.sense_map[LINK_SM_WATCH(3u + k)] = (old_ch[k] == 0xFFu)
            ? (uint16_t)LINK_SM_WATCH_NONE
            : (uint16_t)LINK_SM_WATCH_OUT(old_ch[k]);
    }
    CHECK(rbmod_order_store(&s));
    CHECK_EQ(read_back(&s, &r),
             BIND_READ_OK);
    for (unsigned k = 0; k < n; ++k) {
        CHECK_EQ(outbind_group_of(&r.bind, at(gpios[k])),
                 outbind_group_of(&b, at(gpios[k])));
    }
    CHECK_EQ(memcmp(r.bind.pins, b.pins, sizeof(b.pins)), 0);
    for (unsigned k = 0; k < 4u; ++k) {
        const uint8_t ch = channel_of(s.slots, k_old_out[k]);
        CHECK_EQ(ch == 0xFFu, old_ch[k] == 0xFFu);
        if (ch == 0xFFu) {
            continue;
        }
        /* Its channel settings and its watch went with the pin. */
        CHECK_EQ(s.chan_cfg[ch * LINK_CC_STRIDE + LINK_CC_SLEW],
                 100u + k_old_out[k]);
        CHECK_EQ(s.sense_map[LINK_SM_WATCH(3u + k)], LINK_SM_WATCH_OUT(ch));
    }
    /* A second start moves nothing. */
    static out_store_t again;
    again = s;
    CHECK(!rbmod_order_store(&again));
    CHECK_EQ(memcmp(&again, &s, sizeof(s)), 0);
}

TEST_CASE(four_outputs_kept_in_the_old_order_read_back_on_the_same_pins)
{
    static const uint8_t g[4] = { 2u, 4u, 5u, 1u };
    static const char *const p[4] = { "SERVO PWM", "SERVO PWM", "SERVO PWM",
                                      "DSHOT300" };
    survives(g, p, 4u);
    static const char *const q[4] = { "SERVO PWM", "MOTOR PWM", "MOTOR PWM",
                                      "SERVO PWM" };
    survives(g, q, 4u);
}

TEST_CASE(gpio_5_4_and_2_kept_in_the_old_order_read_back_on_the_same_pins)
{
    static const uint8_t g[3] = { 5u, 4u, 2u };
    static const char *const p[3] = { "SERVO PWM", "SERVO PWM", "DSHOT300" };
    survives(g, p, 3u);
}

TEST_CASE(a_page_in_position_order_stays_as_it_is)
{
    outbind_t b;
    static const uint8_t g[2] = { 5u, 1u };
    static const char *const p[2] = { "SERVO PWM", "DSHOT300" };
    bind(&b, g, p, 2u);
    uint16_t slots[LINK_OS_COUNT], cfg[LINK_CC_COUNT];
    outbind_to_slots(&b, slots);
    outbind_to_chan_cfg(&b, cfg, 1000u, 2000u);
    uint16_t was[LINK_OS_COUNT];
    memcpy(was, slots, sizeof(was));
    uint8_t map[LINK_OUT_CHANNELS];
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
    CHECK_EQ(memcmp(was, slots, sizeof(was)), 0);
    for (uint8_t c = 0; c < 2u; ++c) {
        CHECK_EQ(map[c], c);
    }
    CHECK_EQ(map[2], RBMOD_ORDER_NONE);
    /* Nothing bound: nothing to move. */
    outputs_slots_defaults(slots);
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
}

TEST_CASE(a_page_no_binding_renders_is_left_alone)
{
    uint16_t slots[LINK_OS_COUNT], cfg[LINK_CC_COUNT];
    uint8_t map[LINK_OUT_CHANNELS];
    memset(cfg, 0, sizeof(cfg));
    /* GPIO 4 then GPIO 5 with channels that do not run on from 0. */
    outputs_slots_defaults(slots);
    slots[LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_PWM;
    slots[LINK_OS_PIN] = 4u;
    slots[LINK_OS_RANGE] = LINK_OS_RANGE_OF(1u, 1u);
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
    /* A pin that is no output. */
    slots[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 1u);
    slots[LINK_OS_PIN] = 13u;
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
    /* One pin twice. */
    slots[LINK_OS_PIN] = 4u;
    memcpy(&slots[LINK_OS_STRIDE], slots, sizeof(uint16_t) * LINK_OS_STRIDE);
    slots[LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(1u, 1u);
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
    /* A bound slot after an unbound one. */
    memset(slots, 0, sizeof(uint16_t) * LINK_OS_STRIDE);
    CHECK(!rbmod_order_slots(RBMOD, slots, cfg, map));
    /* No page, no board. */
    CHECK(!rbmod_order_slots(RBMOD, NULL, cfg, map));
    CHECK(!rbmod_order_slots(0xBEEFu, slots, cfg, map));
    CHECK_EQ(map[3], 3u);
    CHECK(!rbmod_order_store(NULL));
}

TEST_CASE(the_iomcus_watches_and_port_settings_follow_their_pins)
{
    static out_store_t s;
    memset(&s, 0, sizeof(s));
    /* Ports 0 to 3 of the old order: GPIO 13, 14, 15, 0, each with its
     * own SLEW, and port 1 (GPIO 14) watched. */
    for (unsigned n = 0; n < 4u; ++n) {
        s.prog[n * PROG_PORT_KEPT + 1u] = (uint16_t)(10u + n);
    }
    s.prog_func = 0x4321u;
    s.sense_map[LINK_SM_WATCH(5u)] = (uint16_t)LINK_SM_WATCH_PORT(1u);
    s.sense_map[LINK_SM_WATCH(6u)] = (uint16_t)LINK_SM_WATCH_PORT(3u);
    s.sense_map[LINK_SM_WATCH(0u)] = (uint16_t)LINK_SM_WATCH_RAIL_B;
    CHECK(rbmod_order_store(&s));
    CHECK_EQ(s.order, OUT_STORE_ORDER_POSITIONS);
    /* GPIO 14 is port 2 now, GPIO 0 port 0; rails stay. */
    CHECK_EQ(s.sense_map[LINK_SM_WATCH(5u)], LINK_SM_WATCH_PORT(2u));
    CHECK_EQ(s.sense_map[LINK_SM_WATCH(6u)], LINK_SM_WATCH_PORT(0u));
    CHECK_EQ(s.sense_map[LINK_SM_WATCH(0u)], LINK_SM_WATCH_RAIL_B);
    static const uint16_t k_slew[4] = { 13u, 10u, 11u, 12u };
    for (unsigned n = 0; n < 4u; ++n) {
        CHECK_EQ(s.prog[n * PROG_PORT_KEPT + 1u], k_slew[n]);
    }
    CHECK_EQ(s.prog_func, 0x3214u);
    /* Once: the record's order field holds it. */
    CHECK(!rbmod_order_store(&s));
    CHECK_EQ(s.sense_map[LINK_SM_WATCH(5u)], LINK_SM_WATCH_PORT(2u));
    /* A watch value past the channels stays. */
    uint8_t map[LINK_OUT_CHANNELS];
    memset(map, RBMOD_ORDER_NONE, sizeof(map));
    CHECK_EQ(rbmod_order_watch((uint16_t)LINK_SM_WATCH_OUT(2u), map, true),
             LINK_SM_WATCH_OUT(2u));
    CHECK_EQ(rbmod_order_watch((uint16_t)LINK_SM_WATCH_PORT(2u), map, false),
             LINK_SM_WATCH_PORT(2u));
}

static bool g_hold;
static bool hold_target(setting_id_t id)
{
    return g_hold && id == SET_SERVO_TARGET;
}

TEST_CASE(the_panels_out_rows_follow_their_leads_once)
{
    /* SERVO PWM on GPIO 2 and 4, DSHOT300 on GPIO 1.  Before 4.48: GPIO 2
     * OUT 1, GPIO 4 OUT 2, GPIO 1 OUT 3.  Now: GPIO 4 OUT 1, GPIO 2 OUT 2,
     * GPIO 1 OUT 3. */
    outbind_t b;
    static const uint8_t g[3] = { 2u, 4u, 1u };
    static const char *const p[3] = { "SERVO PWM", "SERVO PWM", "DSHOT300" };
    bind(&b, g, p, 3u);
    uint8_t map[LINK_OUT_CHANNELS];
    CHECK(rbmod_order_channels(&b, map));
    CHECK_EQ(map[0], 1u);
    CHECK_EQ(map[1], 0u);
    CHECK_EQ(map[2], 2u);
    CHECK_EQ(map[3], RBMOD_ORDER_NONE);

    settings_init();
    settings_set(SET_RBMOD_PORTS, 1.0f);
    settings_set(SET_INA_W(3), (float)SENS_W_OUT_1);        /* GPIO 2 */
    settings_set(SET_INA_W(4), (float)(SENS_W_OUT_1 + 1));  /* GPIO 4 */
    settings_set(SET_INA_W(5), (float)(SENS_W_OUT_1 + 2));  /* GPIO 1 */
    settings_set(SET_INA_W(6), (float)SENS_W_PORT_1);
    /* Not from an IOmcu before 4.48, whose binding has not moved. */
    CHECK(!ui_board_order_outputs(&b, false, NULL));
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_OUT_1);
    /* Nor while a session holds the target: the key that ends the move
     * could not be set, and the rows would move at every frame. */
    settings_set_hold(hold_target);
    g_hold = true;
    CHECK(!ui_board_order_outputs(&b, true, NULL));
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_OUT_1);
    g_hold = false;
    CHECK(ui_board_order_outputs(&b, true, NULL));
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_OUT_1 + 1);
    CHECK_EQ(settings_get_int(SET_INA_W(4)), SENS_W_OUT_1);
    CHECK_EQ(settings_get_int(SET_INA_W(5)), SENS_W_OUT_1 + 2);
    CHECK_EQ(settings_get_int(SET_INA_W(6)), SENS_W_PORT_1);
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 2);
    /* Once. */
    CHECK(!ui_board_order_outputs(&b, true, NULL));
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_OUT_1 + 1);
    /* Another board's binding maps nothing. */
    outbind_t other;
    outbind_init(&other);
    CHECK(!rbmod_order_channels(&other, map));
    CHECK(!rbmod_order_channels(NULL, map));
}

int main(void)
{
    RUN(four_outputs_kept_in_the_old_order_read_back_on_the_same_pins);
    RUN(gpio_5_4_and_2_kept_in_the_old_order_read_back_on_the_same_pins);
    RUN(a_page_in_position_order_stays_as_it_is);
    RUN(a_page_no_binding_renders_is_left_alone);
    RUN(the_iomcus_watches_and_port_settings_follow_their_pins);
    RUN(the_panels_out_rows_follow_their_leads_once);
    return test_summary("rbmod_order");
}
