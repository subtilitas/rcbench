/**
 * @file
 * @brief The receiver map's suites' bench: the rbmod carrier with its four
 *        outputs, the screen that binds them, and both ends of the
 *        pass-through with the binding's way between them.
 *
 * J2-n follows CHn, J2-2 and J2-4 reversed.  What an output follows is read
 * as the IOmcu does it, slot to channel to MAP.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "outputs.h"
#include "outputs_screen_rig.h"
#include "rx_pass.h"
#include "rx_pass_link.h"
#include "rbmod_told.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "ui_board.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)
#define REV LINK_RP_MAP_REVERSE

/** @brief J2-1 to J2-4. */
static const uint8_t k_j2[4] = { 1u, 2u, 4u, 5u };

/** @brief @p n pins of @p board as SERVO PWM. */
static inline outbind_t servos(uint16_t board, const uint8_t *gpio, unsigned n)
{
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, board);
    outbind_set_proto(&b, (uint8_t)proto_row("SERVO PWM"));
    for (unsigned i = 0u; i < n; ++i) {
        CHECK(outbind_toggle(&b, outbind_index_of(board, gpio[i])));
    }
    return b;
}

/** @brief What the IOmcu holds, read by the screen. */
static inline void reads(const outbind_t *b)
{
    bind_reading_t r;
    read_back(b, &r);
    CHECK_EQ(r.state, BIND_READ_OK);
    outputs_screen_set_reading(&r);
}

/** @brief The map's entry of the output on @p gpio, by the slots of the
 *         binding @p b; 0xFFFF for a pin no servo is on. */
static inline uint16_t follows_in(const outbind_t *b, uint8_t gpio)
{
    uint16_t slots[LINK_OS_ALL] = { 0 };
    (void)outbind_to_slots(b, slots);
    for (unsigned s = 0u; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &slots[(size_t)s * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_PWM
            && r[LINK_OS_PIN] == gpio) {
            return rxp_map_get(LINK_OS_FIRST(r[LINK_OS_RANGE]));
        }
    }
    return 0xFFFFu;
}

/** @brief The same for the binding on the screen. */
static inline uint16_t follows(uint8_t gpio)
{
    return follows_in(outputs_screen_binding(), gpio);
}

/** @brief Gives the output on @p gpio its entry. */
static inline void map_output(uint8_t gpio, uint16_t entry)
{
    const outbind_t *b = outputs_screen_binding();
    const int k = rxp_cell_channel(b, outbind_index_of(b->board, gpio));
    CHECK(k >= 0);
    CHECK(rxp_map_set((unsigned)k, entry));
}

/** @brief The carrier of version @p rev, its four outputs bound and mapped:
 *         J2-n follows CHn, J2-2 and J2-4 reversed. */
static inline void four(uint8_t rev)
{
    fresh();
    rxp_ui_feed(NULL);
    rxp_map_reset();
    outbind_rbmod_rev_set(rev);
    ui_board_set(RBMOD);
    rbmod_told();
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    const outbind_t b = servos(RBMOD, k_j2, 4u);
    reads(&b);
    for (unsigned n = 0u; n < 4u; ++n) {
        map_output(k_j2[n], (uint16_t)((n + 1u) | ((n & 1u) != 0u ? REV : 0u)));
    }
    ui_router_set_alert(NULL);
}

/** @brief Entry J2-@p n was given. */
static inline uint16_t own(unsigned n)
{
    return (uint16_t)(n | ((n & 1u) == 0u ? REV : 0u));
}

/** @brief A tap on the grid cell of J2-@p n. */
static inline void tap_j2(unsigned n)
{
    const int col = (int)(n - 1u) / OU_GRID_ROWS;
    const int row = (int)(n - 1u) % OU_GRID_ROWS;
    tap(OU_GRID_X + col * (OU_CELL_W + OU_CELL_GAP) + OU_CELL_W / 2,
        OU_GRID_Y + row * (OU_CELL_H + OU_ROW_GAP) + OU_CELL_H / 2);
}

/** @brief The outputs of @p bound (bit n, J2-n+1) follow their own channel. */
static inline void own_all(unsigned bound, const char *what)
{
    for (unsigned n = 1u; n <= 4u; ++n) {
        const uint16_t want = (bound >> (n - 1u) & 1u) != 0u ? own(n) : 0xFFFFu;
        const uint16_t got = follows(k_j2[n - 1u]);
        if (got != want) {
            T_FAIL("%s: J2-%u follows 0x%X, want 0x%X", what, n, got, want);
        }
    }
}

/* ------------------------------------------------------------- both ends */

/** @brief The IOmcu. */
static struct {
    outputs_t o;
    rx_pass_t p;
    outbind_t b;            /**< the binding in force */
} far;

/** @brief The panel's control task. */
static struct {
    rx_pass_link_t l;
    outbind_t queue[16];    /**< the edits on their way */
    unsigned  queued;
    bool      refuse;       /**< the IOmcu takes no binding */
    bool      mute;         /**< a reading of the binding fails */
    bool      fresh;        /**< a reading the screens have not taken */
    bind_reading_t r;
    uint32_t  no;
    uint32_t  ms;
} ctl;

/** @brief The page as the IOmcu serves it. */
static inline int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    const rx_pass_ctx_t c = { false, true, (uint8_t)RXBUS_SBUS };
    (void)ctx;
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        const uint8_t nack = rx_pass_write(&far.p, x->off, x->n, x->regs, &c,
                                           ctl.ms);
        return nack == 0u ? RX_LINK_ACK : (int)nack;
    }
    rx_pass_read(&far.p, x->off, x->n, regs, ctl.ms);
    return RX_LINK_ACK;
}

/** @brief The binding put into the bank. */
static inline void far_bind(const outbind_t *b)
{
    uint16_t slots[LINK_OS_ALL] = { 0 }, cc[LINK_CC_ALL] = { 0 };
    far.b = *b;
    outbind_to_chan_cfg(b, cc, 1000u, 2000u);
    (void)outbind_to_slots(b, slots);
    outputs_chan_cfg_apply(&far.o, cc);
    outputs_slots_apply(&far.o, slots);
}

/** @brief The outputs read back, as read_outputs_binding() posts them. */
static inline void ctl_read(void)
{
    ctl.no = rx_pass_link_rebound(&ctl.l);
    if (ctl.mute) {
        (void)bind_link_classify(&ctl.r, RBMOD, NULL, NULL);
    } else {
        read_back(&far.b, &ctl.r);
    }
    ctl.fresh = true;
}

/** @brief The screens' binding to the control task. */
static inline void queue(const outbind_t *b)
{
    if (ctl.queued < sizeof(ctl.queue) / sizeof(ctl.queue[0])) {
        ctl.queue[ctl.queued++] = *b;
    }
}

/** @brief What each output the IOmcu drives follows is its own channel or
 *         none, whenever an ARM would be taken now. */
static inline void armed_is_right(const char *what)
{
    if (!rx_pass_link_arm_ok(&ctl.l)) {
        return;
    }
    for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
        const out_slot_t *o = &far.o.slot[s];
        if (o->driver != OUT_DRIVER_PWM || o->first_channel >= 16u) {
            continue;
        }
        const uint16_t e = far.p.map[o->first_channel];
        unsigned n = 1u;
        while (n < 4u && k_j2[n - 1u] != o->pin) {
            ++n;
        }
        if (e != 0u && e != own(n)) {
            T_FAIL("%s, %ums: J2-%u would follow 0x%X", what, ctl.ms, n, e);
        }
    }
}

/** @brief One pass of the control task, in panel_rx.c's order.  @param drain
 *         it takes the edits queued. */
static inline void ctl_pass(bool drain, const char *what)
{
    uint16_t map[LINK_RP_CHANNELS];
    ctl.ms += 5u;
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 0u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    armed_is_right(what);
    for (unsigned i = 0u; drain && i < ctl.queued; ++i) {
        (void)rx_pass_link_rebound(&ctl.l);
        if (!ctl.refuse) {
            far_bind(&ctl.queue[i]);
        }
        armed_is_right(what);
        ctl_read();
        armed_is_right(what);
    }
    ctl.queued = drain ? 0u : ctl.queued;
    rx_pass_step(&far.p, true, ctl.ms);
    (void)rx_pass_link_service(&ctl.l, ctl.ms, true, true, xchg, NULL);
    armed_is_right(what);
}

/** @brief One frame of the screens: the reading taken. */
static inline void ui_frame(void)
{
    rx_pass_feed_t f;
    rx_pass_link_feed(&ctl.l, &f);
    rxp_ui_feed(&f);
    if (ctl.fresh) {
        ctl.fresh = false;
        ctl.r.number = ctl.no;
        outputs_screen_set_reading(&ctl.r);
    }
}

static inline uint32_t no_stops(void) { return 0u; }

/** @brief Both ends up, four outputs mapped, the pass-through on. */
static inline void bench(void)
{
    four(OUTBIND_RBMOD_V2);
    memset(&far, 0, sizeof(far));
    memset(&ctl, 0, sizeof(ctl));
    ctl.ms = 1000u;
    outputs_init(&far.o, ctl.ms);
    rx_pass_init(&far.p, &far.o);
    far_bind(outputs_screen_binding());
    rx_pass_link_init(&ctl.l);
    rx_pass_link_set_stop_source(&ctl.l, no_stops);
    rx_pass_link_came_up(&ctl.l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    outputs_screen_set_apply(queue);
    rxp_map_publish();
    ctl_read();
    uint16_t map[LINK_RP_CHANNELS];
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    ctl_pass(true, "start");
    CHECK(!rx_pass_link_arm_ok(&ctl.l));    /* the screens have not read */
    ui_frame();
    for (int i = 0; i < 40; ++i) {
        ctl_pass(true, "start");
    }
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    choose_named("SERVO PWM");
}

/** @brief Passes and frames until the ends agree. */
static inline void settle(const char *what)
{
    ctl.refuse = false;
    ctl.mute = false;
    ctl_read();
    for (int i = 0; i < 60; ++i) {
        ctl_pass(true, what);
        ui_frame();
    }
    if (!rx_pass_link_arm_ok(&ctl.l)) {
        T_FAIL("%s: no ARM after 300ms", what);
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        CHECK_EQ(far.p.map[k], rxp_map_get(k));
    }
}
