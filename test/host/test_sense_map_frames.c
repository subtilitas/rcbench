/**
 * @file
 * @brief The panel's SENSE_MAP writes (sense_map_link.h), a frame at a time,
 *        on the IOmcu's own page (sense_map.h), which judges the whole map at
 *        every frame.
 *
 * Cases:
 * - every_frame_between_two_maps_is_taken
 * - a_write_refused_halfway_leaves_the_held_map_the_pages
 * - a_channel_gets_its_shunt_and_the_1khz_in_one_edit
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "board_fix.h"
#include "link_can.h"
#include "link_msg.h"
#include "link_pages_sense_map.h"
#include "out_bind.h"
#include "outputs.h"
#include "sense_map.h"
#include "sense_map_link.h"
#include "sense_page.h"

/** @brief Both ends of the page. */
static struct {
    sense_page_t           page;   /**< the IOmcu's                         */
    outputs_t              out;    /**< its bank, at rest                   */
    const outbind_roles_t *roles;  /**< its board's, NULL for free pins     */
    sense_map_link_t       ml;     /**< the panel's                         */
    uint32_t               now;    /**< the clock, ms                       */
    unsigned               frames; /**< the frames written                  */
} rig;

/* One exchange as the IOmcu judges it (sense_map_wr()). */
static int carry(const sense_map_link_op_t *op, uint16_t *regs)
{
    if (!op->write) {
        sense_map_read(&rig.page, op->off, op->n, regs);
        return SENSE_MAP_LINK_ACK;
    }
    ++rig.frames;
    CHECK(op->n >= 1u && op->n <= LINK_CAN_REGS_PER_FRAME);
    CHECK((unsigned)op->off + op->n <= (unsigned)LINK_SM_KEPT);
    uint16_t next[LINK_SM_KEPT];
    sense_map_read(&rig.page, 0u, (uint8_t)LINK_SM_KEPT, next);
    memcpy(&next[op->off], op->regs, op->n * sizeof(uint16_t));
    if (!board_fix_map_ok(rig.roles, next)) {
        return LINK_NACK_BAD_VALUE;
    }
    return (int)sense_map_write(&rig.page, op->off, op->n, op->regs, &rig.out,
                                0u);
}

/* What is owed of @p w, 500ms after the edit. */
static void ask(const sense_map_want_t *w)
{
    sense_map_link_op_t op;
    rig.frames = 0u;
    sense_map_link_want(&rig.ml, w, rig.now);
    rig.now += SENSE_MAP_LINK_SETTLE_MS;
    for (unsigned k = 0u; k < 20u
         && sense_map_link_next(&rig.ml, rig.now, true, &op); ++k) {
        uint16_t regs[LINK_MAX_REGS];
        const int res = carry(&op, regs);
        sense_map_link_done(&rig.ml, res, op.write ? NULL : regs, rig.now);
    }
}

static bool page_is(const uint16_t *map)
{
    uint16_t now[LINK_SM_KEPT];
    sense_map_read(&rig.page, 0u, (uint8_t)LINK_SM_KEPT, now);
    return memcmp(now, map, sizeof(now)) == 0;
}

/* An IOmcu on @p roles whose page holds @p map, just read. */
static void begin(const outbind_roles_t *roles, const sense_map_want_t *map)
{
    memset(&rig, 0, sizeof(rig));
    rig.roles = roles;
    outputs_init(&rig.out, 0u);
    sense_page_init(&rig.page);
    CHECK_EQ(sense_map_restore(&rig.page, map->regs, 1u, &rig.out, 0u), 0u);
    sense_map_link_init(&rig.ml);
    sense_map_link_came_up(&rig.ml, LINK_MINOR_SENSE_RAILS, rig.now);
}

static uint32_t rnd(void)
{
    static uint32_t x = 1u;
    x = x * 1664525u + 1013904223u;
    return x >> 16;
}

/* Some map the page takes: 0 to 4 parts, some channels off. */
static sense_map_want_t any_map(void)
{
    sense_map_want_t w;
    memset(&w, 0, sizeof(w));
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        w.regs[LINK_SM_SHUNT(c)] =
            (rnd() & 1u) != 0u ? (uint16_t)(50u + (rnd() & 3u)) : 0u;
        w.regs[LINK_SM_WATCH(c)] = (uint16_t)LINK_SM_WATCH_OUT(rnd() & 3u);
    }
    for (unsigned a = 0u; a < LINK_SM_PARTS; ++a) {
        const uint16_t *sh = &w.regs[LINK_SM_SHUNT(3u * a)];
        if ((rnd() & 1u) != 0u && (sh[0] | sh[1] | sh[2]) != 0u) {
            w.regs[LINK_SM_ENABLE] |= (uint16_t)(1u << a);
        }
    }
    const unsigned f = rnd() % LINK_SM_CHANNELS;
    const bool read = (w.regs[LINK_SM_ENABLE] & (1u << (f / 3u))) != 0u
                      && w.regs[LINK_SM_SHUNT(f)] != 0u;
    w.regs[LINK_SM_FAST] = read ? (uint16_t)f : (uint16_t)LINK_SM_FAST_NONE;
    return w;
}

/* The rbmod carrier's own map, FAST on @p fast. */
static sense_map_want_t carrier_map(uint16_t fast)
{
    const outbind_roles_t *r = outbind_roles((uint16_t)OUTBIND_BOARD_RBMOD);
    sense_map_want_t w;
    memset(&w, 0, sizeof(w));
    w.regs[LINK_SM_ENABLE] = 1u;
    w.regs[LINK_SM_FAST] = fast;
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        w.regs[LINK_SM_SHUNT(c)] = 1000u;
    }
    for (unsigned c = 0u; c < 3u; ++c) {
        w.regs[LINK_SM_WATCH(c)] = r->ina.watch[c];
    }
    return w;
}

TEST_CASE(every_frame_between_two_maps_is_taken)
{
    sense_map_want_t w = any_map();
    begin(NULL, &w);
    for (unsigned i = 0u; i < 5000u; ++i) {
        w = any_map();
        ask(&w);
        CHECK(!rig.ml.refused);
        CHECK(rig.frames <= 9u);
        CHECK(page_is(w.regs));
        CHECK(sense_map_link_held(&rig.ml));
    }
}

/* The rows of a panel that has not taken over the carrier's channels yet: a
 * shunt goes over, the WATCH values are refused, and FAST with them. */
TEST_CASE(a_write_refused_halfway_leaves_the_held_map_the_pages)
{
    const outbind_roles_t *r = outbind_roles((uint16_t)OUTBIND_BOARD_RBMOD);
    const sense_map_want_t good = carrier_map(2u);
    begin(r, &good);
    ask(&good);
    CHECK_EQ(rig.frames, 0u);
    CHECK(sense_map_link_held(&rig.ml));
    sense_map_want_t w = good;
    w.regs[LINK_SM_FAST] = (uint16_t)LINK_SM_FAST_NONE;
    w.regs[LINK_SM_SHUNT(0)] = 444u;
    w.regs[LINK_SM_WATCH(0)] = LINK_SM_WATCH_OUT(0);
    ask(&w);
    CHECK_EQ(rig.frames, 2u);
    CHECK(rig.ml.refused);
    CHECK(page_is(rig.ml.held));
    CHECK_EQ(rig.ml.held[LINK_SM_SHUNT(0)], 444u);
    CHECK_EQ(rig.ml.held[LINK_SM_FAST], 2u);
    /* The board's map again: the panel knows what the page lacks of it. */
    ask(&good);
    CHECK_EQ(rig.frames, 1u);
    CHECK(page_is(good.regs));
    CHECK(sense_map_link_held(&rig.ml));
}

TEST_CASE(a_channel_gets_its_shunt_and_the_1khz_in_one_edit)
{
    sense_map_want_t w = carrier_map(0u);
    w.regs[LINK_SM_SHUNT(2)] = 0u;
    begin(NULL, &w);
    w.regs[LINK_SM_SHUNT(2)] = 1000u;
    w.regs[LINK_SM_FAST] = 2u;
    ask(&w);
    CHECK_EQ(rig.frames, 2u);
    CHECK(!rig.ml.refused);
    CHECK(page_is(w.regs));
}

int main(void)
{
    RUN(every_frame_between_two_maps_is_taken);
    RUN(a_write_refused_halfway_leaves_the_held_map_the_pages);
    RUN(a_channel_gets_its_shunt_and_the_1khz_in_one_edit);
    return test_summary("sense_map_frames");
}
