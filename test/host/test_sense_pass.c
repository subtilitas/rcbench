/**
 * @file
 * @brief The panel's passes over the SENSE_MAP and SENSE pages (sense_pass.h)
 *        against the IOmcu's own pages, frame by frame over a link port: the
 *        port's `between` after each exchange, and the order of the two pages
 *        when an INA3221 part and the INA228 change addresses in one edit; an
 *        exchange nobody answers, one the IOmcu refuses, a bank that is not at
 *        rest, and the most a pass carries.
 *
 * Cases:
 * - the_port_runs_its_own_work_after_every_exchange
 * - a_part_takes_the_address_the_ina228_leaves
 * - the_ina228_takes_the_address_a_part_leaves
 * - the_ina228_and_a_part_swap_addresses
 * - no_change_of_addresses_and_pins_is_refused_or_waits_for_ever
 * - a_lost_exchange_ends_its_pass_and_the_change_still_arrives
 * - the_ina228_waits_while_a_part_may_stand_at_its_address
 * - a_map_page_that_never_answers_holds_the_ina228_1s
 * - a_refused_frame_is_no_held_map
 * - a_bank_not_at_rest_gets_reads_alone
 * - a_whole_map_and_its_status_fit_one_pass
 * - a_pass_without_one_of_its_ends_changes_nothing
 * - new_shunts_go_while_a_part_waits_for_its_address
 * - the_parts_a_map_takes_out_are_named_until_the_page_took_it
 * - the_ina228_moves_only_on_a_page_that_is_read_and_takes_it
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "link_can.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_port.h"
#include "link_version.h"
#include "outputs.h"
#include "sense_link.h"
#include "sense_map.h"
#include "sense_map_link.h"
#include "sense_page.h"
#include "sense_pass.h"

/** @brief The panel's poll, ms. */
#define POLL_MS 50u
/** @brief A change is through: 500ms of rest and 5 polls. */
#define THROUGH 15u
/** @brief A map of 4 parts from an empty page: 4 frames of shunts, 3 of WATCH
 *         values, and ENABLE with FAST. */
#define FULL_FRAMES 8u

/** @brief What the monitors are to be: one end of a change. */
typedef struct {
    uint8_t i228;    /**< the INA228's address, 0 for off                   */
    uint8_t parts;   /**< the INA3221 parts fitted, bit 0 at 0x40           */
    uint8_t sda;     /**< the sensor bus's SDA; SCL is the pin above it     */
} bench_t;

/** @brief Both ends. */
static struct {
    outputs_t        out;        /**< the IOmcu's bank, at rest             */
    sense_page_t     page;       /**< its pages                             */
    link_dev_t       dev;        /**< its end of the link                   */
    link_host_t      host;       /**< the panel's end                       */
    sense_link_t     sl;         /**< the panel's end of SENSE              */
    sense_map_link_t ml;         /**< the panel's end of SENSE_MAP          */
    sense_setup_t    want;       /**< as published                          */
    sense_map_want_t map;        /**< as published                          */
    uint32_t         now;        /**< the one clock, ms                     */
    unsigned         exchanges;  /**< requests carried                      */
    unsigned         writes;     /**< of them, writes                       */
    unsigned         nacks;      /**< of them, refused                      */
    unsigned         betweens;   /**< calls of the port's between           */
    bool             owed;       /**< an exchange, and no between since     */
    unsigned         missed;     /**< exchanges begun while it was owed     */
    unsigned         lose;       /**< the exchange nobody answers, 0 none   */
    bool             lose_req;   /**< its request is lost, not its answer   */
    unsigned         mute;       /**< requests to SENSE_MAP still to be lost */
} rig;

static void rd_id(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    memset(out, 0, n * sizeof(out[0]));
}

static void rd_sense(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_page_read(&rig.page, off, n, out);
}

static uint8_t wr_sense(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return sense_page_write(&rig.page, off, n, in, &rig.out, 0u);
}

static void rd_servo(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_servo_read(&rig.page, off, n, out);
}

static void rd_win(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_win_read(&rig.page, off, n, out);
}

static void rd_map(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_map_read(&rig.page, off, n, out);
}

static uint8_t wr_map(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return sense_map_write(&rig.page, off, n, in, &rig.out, 0u);
}

/** @brief The IOmcu's pages the monitors use. */
static const link_page_t k_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, rd_id, NULL },
    { LINK_PAGE_SENSE, LINK_SN_COUNT, rd_sense, wr_sense },
    { LINK_PAGE_SERVO_SENSE, LINK_SS_COUNT, rd_servo, NULL },
    { LINK_PAGE_SERVO_WIN, LINK_SW_COUNT, rd_win, NULL },
    { LINK_PAGE_SENSE_MAP, LINK_SM_COUNT, rd_map, wr_map },
};

/* One exchange over the frames of the bus, 1ms long; the one at rig.lose
 * brings no answer. */
static bool carry(void *ctx, link_host_t *h, const link_msg_t *req,
                  link_msg_t *reply)
{
    (void)ctx;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    link_msg_t in, ans, part;
    rig.missed += rig.owed ? 1u : 0u;
    rig.owed = true;
    ++rig.exchanges;
    ++rig.now;
    CHECK_EQ(link_can_encode(req, f, LINK_CAN_MAX_FRAMES), 1u);
    CHECK(link_can_decode(&f[0], &in));
    if (in.page == LINK_PAGE_SENSE_MAP && rig.mute != 0u) {
        --rig.mute;
        link_host_abandon(h);
        return false;
    }
    const bool lost = rig.exchanges == rig.lose;
    if (lost && rig.lose_req) {
        link_host_abandon(h);
        return false;
    }
    CHECK(link_dev_dispatch(&rig.dev, &in, &ans, rig.now));
    rig.writes += in.op == LINK_OP_WRITE ? 1u : 0u;
    rig.nacks += ans.op == LINK_OP_NACK ? 1u : 0u;
    const size_t n = lost ? 0u : link_can_encode(&ans, f, LINK_CAN_MAX_FRAMES);
    for (size_t i = 0u; i < n; ++i) {
        if (link_can_decode(&f[i], &part)
            && link_host_accept(h, &part, rig.now, reply)) {
            return true;
        }
    }
    link_host_abandon(h);
    return false;
}

static uint32_t port_ms(void *ctx)
{
    (void)ctx;
    return rig.now;
}

/* The panel's safety loop: no request may stand on the link then. */
static void between(void *ctx)
{
    (void)ctx;
    CHECK(!link_host_pending(&rig.host));
    rig.owed = false;
    ++rig.betweens;
}

static const link_port_t k_port = { carry, port_ms, NULL, between };

/* publish_sense() for @p b: every shunt 100.0mOhm, the 1kHz channel CH1 of
 * the lowest part. */
static void publish(const bench_t *b)
{
    unsigned low = 0u;
    while (low < LINK_SM_PARTS && (b->parts & (1u << low)) == 0u) {
        ++low;
    }
    memset(&rig.map, 0, sizeof(rig.map));
    rig.map.i228_addr = b->i228;
    rig.map.regs[LINK_SM_ENABLE] = b->parts;
    rig.map.regs[LINK_SM_FAST] = low < LINK_SM_PARTS
                                     ? (uint16_t)(3u * low)
                                     : (uint16_t)LINK_SM_FAST_NONE;
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        rig.map.regs[LINK_SM_SHUNT(c)] = 1000u;
        rig.map.regs[LINK_SM_WATCH(c)] = (uint16_t)LINK_SM_WATCH_OUT(c % 4u);
    }
    rig.want = (sense_setup_t){
        .i228 = b->i228 != 0u, .i3221 = b->parts != 0u,
        .sda = (int8_t)b->sda, .scl = (int8_t)(b->sda + 1),
        .i228_addr = b->i228 != 0u ? b->i228 : 0x45u,
        .i228_uohm = 200u, .i228_max_da = 2048u,
        .i3221_addr = (uint8_t)(0x40u + low % LINK_SM_PARTS),
        .i3221_dmohm = 1000u, .i3221_ch = 0x07u, .i3221_parts = b->parts,
        .i3221_unwatched = b->parts == 0u,
    };
}

/* A pass that began after exchange @p before: one nobody answered is its
 * last. */
static void pass_over(unsigned before)
{
    if (rig.lose > before && rig.lose <= rig.exchanges) {
        CHECK_EQ(rig.exchanges, rig.lose);
    }
}

/* sense_map_service() and sense_link_service() on a bench at rest. */
static void polls(unsigned n)
{
    while (n-- > 0u) {
        unsigned before = rig.exchanges;
        sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                       &k_port);
        pass_over(before);
        before = rig.exchanges;
        sense_link_pass(&rig.sl, &rig.want, true, &rig.host, &k_port);
        pass_over(before);
        rig.now += POLL_MS;
    }
}

/* An IOmcu that holds nothing, and a panel just linked with nothing asked. */
static void begin(void)
{
    memset(&rig, 0, sizeof(rig));
    rig.now = 10000u;
    outputs_init(&rig.out, 0u);
    sense_page_init(&rig.page);
    link_dev_init(&rig.dev, k_pages,
                  (uint8_t)(sizeof(k_pages) / sizeof(k_pages[0])), NULL,
                  rig.now);
    link_host_init(&rig.host, rig.now);
    rig.host.held_reads = true;
    rig.host.numbered = true;
    sense_link_init(&rig.sl);
    sense_map_link_init(&rig.ml);
    sense_link_came_up(&rig.sl, LINK_PROTOCOL_MINOR, rig.now);
    sense_map_link_came_up(&rig.ml, LINK_PROTOCOL_MINOR, rig.now);
    sense_link_set_map(&rig.sl, true);
}

/* The panel started again: the IOmcu keeps its pages. */
static void panel_again(void)
{
    sense_link_init(&rig.sl);
    sense_map_link_init(&rig.ml);
    sense_link_came_up(&rig.sl, LINK_PROTOCOL_MINOR, rig.now);
    sense_map_link_came_up(&rig.ml, LINK_PROTOCOL_MINOR, rig.now);
    sense_link_set_map(&rig.sl, true);
}

/* The IOmcu holds @p b and nothing is said about it. */
static bool holds(const bench_t *b)
{
    const uint16_t *s = rig.page.sense;
    const bool on = (s[LINK_SN_ENABLE] & LINK_SN_EN_I228) != 0u;
    return on == (b->i228 != 0u)
           && (!on || s[LINK_SN_I228_ADDR] == b->i228)
           && s[LINK_SN_SDA_PIN] == b->sda
           && memcmp(rig.page.map, rig.map.regs, sizeof(rig.map.regs)) == 0
           && sense_map_link_held(&rig.ml) && sense_link_settled(&rig.sl)
           && rig.nacks == 0u && rig.ml.events == 0u && rig.sl.events == 0u;
}

/* From @p a to @p b in one edit, or with @p start in the settings of a panel
 * that starts again, the second poll @p late ms late.  @return whether the
 * IOmcu came to hold it, no frame refused. */
static bool change(const bench_t *a, const bench_t *b, bool start,
                   unsigned late)
{
    begin();
    publish(a);
    polls(THROUGH);
    if (!holds(a)) {
        return false;
    }
    if (start) {
        panel_again();
    }
    publish(b);
    polls(1u);
    rig.now += late;
    polls(THROUGH);
    return holds(b);
}

/* Four parts onto an empty page, and SENSE after them: each exchange is
 * followed by the port's between before the next goes and before the pass
 * ends. */
TEST_CASE(the_port_runs_its_own_work_after_every_exchange)
{
    const bench_t full = { 0u, 0x0Fu, 16u };
    begin();
    sense_map_pass(&rig.ml, &rig.sl, NULL, NULL, true, &rig.host, &k_port);
    sense_link_pass(&rig.sl, NULL, true, &rig.host, &k_port);
    CHECK_EQ(rig.writes, 0u);
    publish(&full);
    rig.exchanges = rig.writes = rig.betweens = 0u;
    sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                   &k_port);
    CHECK(sense_map_link_held(&rig.ml));
    CHECK_EQ(rig.writes, FULL_FRAMES);
    CHECK_EQ(rig.exchanges, FULL_FRAMES + 1u);     /* and the status read */
    CHECK_EQ(rig.betweens, rig.exchanges);
    CHECK_EQ(rig.missed, 0u);
    rig.exchanges = rig.betweens = 0u;
    sense_link_pass(&rig.sl, &rig.want, true, &rig.host, &k_port);
    CHECK(rig.exchanges > 1u);
    CHECK_EQ(rig.betweens, rig.exchanges);
    CHECK_EQ(rig.missed, 0u);
}

TEST_CASE(a_part_takes_the_address_the_ina228_leaves)
{
    const bench_t a = { 0x41u, 0x01u, 16u };
    const bench_t moved = { 0x45u, 0x03u, 16u };
    const bench_t off = { 0u, 0x03u, 16u };
    for (unsigned i = 0u; i < 2u * POLL_MS; ++i) {
        const unsigned start = i % 2u;
        const unsigned late = i / 2u;
        CHECK(change(&a, &moved, start != 0u, late));
        CHECK(change(&a, &off, start != 0u, late));
    }
}

TEST_CASE(the_ina228_takes_the_address_a_part_leaves)
{
    const bench_t a = { 0x45u, 0x03u, 16u };
    const bench_t b = { 0x41u, 0x01u, 16u };
    for (unsigned i = 0u; i < 2u * POLL_MS; ++i) {
        const unsigned start = i % 2u;
        const unsigned late = i / 2u;
        CHECK(change(&a, &b, start != 0u, late));
    }
}

TEST_CASE(the_ina228_and_a_part_swap_addresses)
{
    const bench_t a = { 0x41u, 0x08u, 16u };
    const bench_t b = { 0x43u, 0x02u, 16u };
    for (unsigned i = 0u; i < 2u * POLL_MS; ++i) {
        const unsigned start = i % 2u;
        const unsigned late = i / 2u;
        CHECK(change(&a, &b, start != 0u, late));
        CHECK(change(&b, &a, start != 0u, late));
    }
}

/* The INA228 off or at 0x40 to 0x44, every set of parts, the pins kept or
 * moved: from each to each. */
TEST_CASE(no_change_of_addresses_and_pins_is_refused_or_waits_for_ever)
{
    unsigned stuck = 0u;
    for (unsigned i = 0u; i < 6u * 16u * 6u * 16u * 2u * 2u; ++i) {
        unsigned k = i;
        const bool start = k % 2u != 0u;
        k /= 2u;
        const uint8_t sda = (k % 2u != 0u) ? 20u : 16u;
        k /= 2u;
        const unsigned from = k % 6u;
        k /= 6u;
        const unsigned to = k % 6u;
        k /= 6u;
        const bench_t a = { (uint8_t)(from == 0u ? 0u : 0x3Fu + from),
                            (uint8_t)(k % 16u), 16u };
        const bench_t b = { (uint8_t)(to == 0u ? 0u : 0x3Fu + to),
                            (uint8_t)(k / 16u), sda };
        if ((from != 0u && ((a.parts >> (from - 1u)) & 1u) != 0u)
            || (to != 0u && ((b.parts >> (to - 1u)) & 1u) != 0u)) {
            continue;                   /* one address for two */
        }
        if (!change(&a, &b, start, 0u) && stuck++ < 5u) {
            printf("  INA228 0x%02X to 0x%02X, parts 0x%X to 0x%X, SDA %u, "
                   "%s: %u refused, page 0x%02X and 0x%X\n",
                   (unsigned)a.i228, (unsigned)b.i228, (unsigned)a.parts,
                   (unsigned)b.parts, (unsigned)sda,
                   start ? "at a start" : "edited", rig.nacks,
                   (unsigned)rig.page.sense[LINK_SN_I228_ADDR],
                   (unsigned)rig.page.map[LINK_SM_ENABLE]);
        }
    }
    CHECK_EQ(stuck, 0u);
}

/* Each exchange of a change lost in turn, the request or its answer, after an
 * edit and at the panel's start: the pass ends there, the next poll reads what
 * the page took, and the IOmcu comes to hold the change with nothing refused
 * and nothing said. */
TEST_CASE(a_lost_exchange_ends_its_pass_and_the_change_still_arrives)
{
    static const struct { bench_t a, b; } k_changes[] = {
        { { 0x41u, 0x08u, 16u }, { 0x45u, 0x0Au, 16u } },    /* 0x41 over */
        { { 0x45u, 0x01u, 16u }, { 0x44u, 0x07u, 20u } },    /* and pins */
        { { 0u, 0x01u, 16u }, { 0x41u, 0x01u, 16u } },
        { { 0x45u, 0x03u, 16u }, { 0x41u, 0x01u, 16u } },    /* a part's */
        { { 0u, 0x0Fu, 16u }, { 0x42u, 0x0Bu, 20u } },
        { { 0x41u, 0x08u, 16u }, { 0x43u, 0x02u, 16u } },    /* swapped */
        { { 0x43u, 0x02u, 16u }, { 0x41u, 0x08u, 20u } },
    };
    const unsigned n = (unsigned)(sizeof(k_changes) / sizeof(k_changes[0]));
    for (unsigned i = 0u; i < n * 2u * 2u * 30u; ++i) {
        const unsigned c = i % n;
        const unsigned k = i / n;
        begin();
        publish(&k_changes[c].a);
        polls(THROUGH);
        CHECK(holds(&k_changes[c].a));
        if (k % 2u != 0u) {
            panel_again();
        }
        publish(&k_changes[c].b);
        rig.lose_req = (k / 2u) % 2u != 0u;
        rig.lose = rig.exchanges + 1u + k / 4u;
        polls(2u * THROUGH);
        CHECK(rig.exchanges > rig.lose);
        CHECK(holds(&k_changes[c].b));
        CHECK_EQ(rig.missed, 0u);
    }
}

/* The panel starts with the INA228 at the address of a part the IOmcu still
 * holds, and the first reads of the map go unanswered: nothing is written
 * until one is, and then the part leaves first. */
TEST_CASE(the_ina228_waits_while_a_part_may_stand_at_its_address)
{
    const bench_t a = { 0x45u, 0x03u, 16u };
    const bench_t b = { 0x41u, 0x01u, 16u };
    begin();
    publish(&a);
    polls(THROUGH);
    CHECK(holds(&a));
    panel_again();
    publish(&b);
    rig.writes = 0u;
    rig.mute = SENSE_MAP_LINK_UNREAD_MAX - 1u;
    polls(SENSE_MAP_LINK_UNREAD_MAX - 1u);
    CHECK_EQ(rig.mute, 0u);
    CHECK_EQ(rig.writes, 0u);
    CHECK(rig.sl.known);
    CHECK_EQ(rig.page.sense[LINK_SN_I228_ADDR], 0x45u);
    CHECK_EQ(rig.page.map[LINK_SM_ENABLE], 0x03u);
    polls(THROUGH);
    CHECK(holds(&b));
    /* A later write of the map lost, and as many reads after it: the count
     * starts anew. */
    const bench_t c = { 0x40u, 0x02u, 16u };
    publish(&c);
    sense_map_link_want(&rig.ml, &rig.map, rig.now);
    sense_link_want(&rig.sl, &rig.want, rig.now);
    rig.now += SENSE_MAP_LINK_SETTLE_MS;
    rig.mute = SENSE_MAP_LINK_UNREAD_MAX;
    polls(SENSE_MAP_LINK_UNREAD_MAX);
    CHECK_EQ(rig.mute, 0u);
    CHECK(!rig.ml.known);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), LINK_SM_FIT_ALL);
    CHECK_EQ(rig.page.sense[LINK_SN_I228_ADDR], 0x41u);
    polls(THROUGH);
    CHECK(holds(&c));
}

/* The map's page never answers, SENSE's does: after 20 reads the INA228 goes
 * on alone.  It gets an address no part has, and one a part still has is
 * refused and said.  A link that comes up again waits anew. */
TEST_CASE(a_map_page_that_never_answers_holds_the_ina228_1s)
{
    const bench_t b = { 0x41u, 0x01u, 16u };
    for (unsigned i = 0u; i < 2u; ++i) {
        const bool stays = i != 0u;
        const bench_t a = { 0x45u, (uint8_t)(stays ? 0x03u : 0x01u), 16u };
        begin();
        publish(&a);
        polls(THROUGH);
        CHECK(holds(&a));
        panel_again();
        publish(&b);
        rig.writes = 0u;
        rig.mute = 1000u;
        polls(SENSE_MAP_LINK_UNREAD_MAX - 1u);
        CHECK_EQ(rig.writes, 0u);
        CHECK_EQ(sense_map_link_leaves(&rig.ml), LINK_SM_FIT_ALL);
        polls(THROUGH);
        CHECK_EQ(sense_map_link_leaves(&rig.ml), 0u);
        CHECK(rig.writes > 0u);
        const bool on = (rig.page.sense[LINK_SN_ENABLE] & LINK_SN_EN_I228)
                        != 0u;
        CHECK_EQ(on, !stays);
        CHECK_EQ(rig.nacks, stays ? 1u : 0u);
        CHECK_EQ(rig.sl.refused_i228 || rig.sl.refused_bus, stays);
        sense_map_link_came_up(&rig.ml, LINK_PROTOCOL_MINOR, rig.now);
        CHECK_EQ(sense_map_link_leaves(&rig.ml), LINK_SM_FIT_ALL);
    }
}

/* The IOmcu's bank drives while the panel holds it for at rest: the page
 * refuses each half's write.  Neither counts as held or goes again. */
TEST_CASE(a_refused_frame_is_no_held_map)
{
    const bench_t b = { 0x45u, 0x01u, 16u };
    begin();
    outputs_arm(&rig.out, true, rig.now);
    publish(&b);
    polls(THROUGH);
    CHECK_EQ(rig.writes, 2u);
    CHECK_EQ(rig.nacks, 2u);
    CHECK_EQ(rig.page.map[LINK_SM_ENABLE], 0u);
    CHECK_EQ(rig.page.sense[LINK_SN_ENABLE], 0u);
    CHECK(!sense_map_link_held(&rig.ml));
    CHECK(sense_map_link_event_stands(&rig.ml, SENSE_MAP_LINK_EV_REFUSED, 0u));
    CHECK_EQ(sense_link_unheld(&rig.sl), SENSE_LINK_ROW_I228);
    /* At rest, and the settings edited: both go. */
    outputs_arm(&rig.out, false, rig.now);
    const bench_t next = { 0x44u, 0x01u, 16u };
    publish(&next);
    rig.map.regs[LINK_SM_SHUNT(0)] = 500u;
    rig.want.i3221_dmohm = 500u;
    rig.nacks = 0u;
    polls(THROUGH);
    CHECK(holds(&next));
}

/* Armed or running at either end: the pages are read, nothing is written. */
TEST_CASE(a_bank_not_at_rest_gets_reads_alone)
{
    const bench_t b = { 0x45u, 0x03u, 16u };
    begin();
    publish(&b);
    for (unsigned i = 0u; i < THROUGH; ++i) {
        sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, false,
                       &rig.host, &k_port);
        sense_link_pass(&rig.sl, &rig.want, false, &rig.host, &k_port);
        rig.now += POLL_MS;
    }
    CHECK(rig.exchanges > 0u);
    CHECK_EQ(rig.writes, 0u);
    CHECK(!sense_map_link_held(&rig.ml));
    polls(THROUGH);
    CHECK(holds(&b));
}

/* The most a pass carries: the page read again after a lost write, a map
 * that differs in every frame and has another part, and the status read. */
TEST_CASE(a_whole_map_and_its_status_fit_one_pass)
{
    const bench_t a = { 0u, 0x01u, 16u };
    const bench_t b = { 0u, 0x08u, 16u };
    begin();
    publish(&a);
    polls(THROUGH);
    CHECK(holds(&a));
    publish(&b);
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        rig.map.regs[LINK_SM_SHUNT(c)] = 500u;
        rig.map.regs[LINK_SM_WATCH(c)] = (uint16_t)LINK_SM_WATCH_OUT(7);
    }
    rig.want.i3221_dmohm = 500u;
    sense_map_link_want(&rig.ml, &rig.map, rig.now);
    sense_link_want(&rig.sl, &rig.want, rig.now);
    rig.now += SENSE_MAP_LINK_SETTLE_MS;
    rig.lose = rig.exchanges + 1u;
    rig.lose_req = true;
    polls(1u);
    CHECK(!sense_map_link_held(&rig.ml));
    rig.writes = rig.exchanges = rig.lose = 0u;
    sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                   &k_port);
    CHECK_EQ(rig.writes, FULL_FRAMES + 1u);        /* 0x40 out first */
    CHECK_EQ(rig.exchanges, FULL_FRAMES + 4u);     /* a read in 2 parts */
    CHECK(rig.ml.have_status);
    CHECK(sense_map_link_held(&rig.ml));
    polls(THROUGH);
    CHECK(holds(&b));
}

TEST_CASE(a_pass_without_one_of_its_ends_changes_nothing)
{
    const bench_t b = { 0x45u, 0x03u, 16u };
    begin();
    publish(&b);
    const sense_map_link_t ml = rig.ml;
    const sense_link_t sl = rig.sl;
    sense_map_pass(NULL, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                   &k_port);
    sense_map_pass(&rig.ml, NULL, &rig.map, &rig.want, true, &rig.host,
                   &k_port);
    sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, NULL, &k_port);
    sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                   NULL);
    sense_link_pass(NULL, &rig.want, true, &rig.host, &k_port);
    sense_link_pass(&rig.sl, &rig.want, true, NULL, &k_port);
    sense_link_pass(&rig.sl, &rig.want, true, &rig.host, NULL);
    sense_map_link_yield(NULL, &rig.sl);
    sense_link_set_map_leaves(NULL, 0x0Fu);
    CHECK_EQ(rig.exchanges, 0u);
    CHECK(memcmp(&ml, &rig.ml, sizeof(ml)) == 0);
    CHECK(memcmp(&sl, &rig.sl, sizeof(sl)) == 0);
}

/* 0x41 waits for the address the INA228 leaves; its shunts do not. */
TEST_CASE(new_shunts_go_while_a_part_waits_for_its_address)
{
    const bench_t a = { 0x41u, 0x01u, 16u };
    const bench_t b = { 0x45u, 0x03u, 16u };
    begin();
    publish(&a);
    polls(THROUGH);
    CHECK(holds(&a));
    publish(&b);
    rig.map.regs[LINK_SM_SHUNT(4)] = 500u;
    sense_map_link_want(&rig.ml, &rig.map, rig.now);
    sense_link_want(&rig.sl, &rig.want, rig.now);
    rig.now += SENSE_MAP_LINK_SETTLE_MS;
    sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                   &k_port);
    CHECK_EQ(rig.page.map[LINK_SM_SHUNT(4)], 500u);
    CHECK_EQ(rig.page.map[LINK_SM_ENABLE], 0x01u);
    CHECK_EQ(rig.nacks, 0u);
    polls(THROUGH);
    CHECK(holds(&b));
}

TEST_CASE(the_parts_a_map_takes_out_are_named_until_the_page_took_it)
{
    const bench_t a = { 0u, 0x03u, 16u };
    const bench_t b = { 0u, 0x01u, 16u };
    begin();
    publish(&a);
    polls(THROUGH);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), 0u);
    publish(&b);
    sense_map_link_want(&rig.ml, &rig.map, rig.now);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), 0x02u);
    rig.now += SENSE_MAP_LINK_SETTLE_MS;
    polls(1u);
    CHECK_EQ(rig.page.map[LINK_SM_ENABLE], 0x01u);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), 0u);
    /* An IOmcu without the page takes no part out. */
    publish(&a);
    polls(THROUGH);
    publish(&b);
    sense_map_link_want(&rig.ml, &rig.map, rig.now);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), 0x02u);
    sense_map_link_t old = rig.ml;
    old.page = false;
    CHECK_EQ(sense_map_link_leaves(&old), 0u);
    sense_map_link_came_up(&rig.ml, LINK_MINOR_SENSE_MAP - 1u, rig.now);
    CHECK_EQ(sense_map_link_leaves(&rig.ml), 0u);
}

/* What sense_link_i228_moves() says, @p from and @p to 0xFF before. */
static bool moves(const sense_link_t *s, uint8_t from, uint8_t to)
{
    uint8_t f = 0xFFu;
    uint8_t t = 0xFFu;
    sense_link_i228_moves(s, &f, &t);
    return f == from && t == to;
}

/* Another address asked, from 0x41 to 0x45, and what takes the move back:
 * a page to be read again, a link that is gone, settings not known yet, a
 * read or the write itself refused. */
TEST_CASE(the_ina228_moves_only_on_a_page_that_is_read_and_takes_it)
{
    const bench_t a = { 0x41u, 0x01u, 16u };
    const bench_t b = { 0x45u, 0x01u, 16u };
    CHECK(moves(NULL, 0u, 0u));
    begin();
    publish(&a);
    polls(THROUGH);
    CHECK(moves(&rig.sl, 0u, 0u));
    publish(&b);
    sense_link_want(&rig.sl, &rig.want, rig.now);
    CHECK(moves(&rig.sl, 0x41u, 0x45u));
    const sense_link_t owed = rig.sl;

    sense_link_reread(&rig.sl);
    CHECK(moves(&rig.sl, 0u, 0u));

    rig.sl = owed;
    sense_link_lost(&rig.sl);
    CHECK(moves(&rig.sl, 0u, 0u));

    /* A status read refused: the IOmcu has not the page. */
    rig.sl = owed;
    sense_link_op_t op;
    CHECK(sense_link_next(&rig.sl, rig.now + SENSE_LINK_READ_MS, false, &op));
    CHECK_EQ(op.kind, SENSE_LINK_OP_STATUS);
    sense_link_done(&rig.sl, LINK_NACK_BAD_PAGE, NULL, rig.now);
    CHECK(moves(&rig.sl, 0u, 0u));

    /* The panel starts: the page is read, SETUP not published. */
    panel_again();
    sense_link_pass(&rig.sl, NULL, true, &rig.host, &k_port);
    CHECK(rig.sl.known);
    CHECK(moves(&rig.sl, 0u, 0u));

    /* 6V across the shunt: no range reads it, and the page refuses it. */
    publish(&b);
    rig.want.i228_uohm = 20000u;
    rig.want.i228_max_da = 3000u;
    polls(THROUGH);
    CHECK(rig.sl.refused_i228);
    CHECK_EQ(rig.page.sense[LINK_SN_I228_ADDR], 0x41u);
    CHECK(moves(&rig.sl, 0u, 0u));
}

int main(void)
{
    RUN(the_port_runs_its_own_work_after_every_exchange);
    RUN(a_part_takes_the_address_the_ina228_leaves);
    RUN(the_ina228_takes_the_address_a_part_leaves);
    RUN(the_ina228_and_a_part_swap_addresses);
    RUN(no_change_of_addresses_and_pins_is_refused_or_waits_for_ever);
    RUN(a_lost_exchange_ends_its_pass_and_the_change_still_arrives);
    RUN(the_ina228_waits_while_a_part_may_stand_at_its_address);
    RUN(a_map_page_that_never_answers_holds_the_ina228_1s);
    RUN(a_refused_frame_is_no_held_map);
    RUN(a_bank_not_at_rest_gets_reads_alone);
    RUN(a_whole_map_and_its_status_fit_one_pass);
    RUN(a_pass_without_one_of_its_ends_changes_nothing);
    RUN(new_shunts_go_while_a_part_waits_for_its_address);
    RUN(the_parts_a_map_takes_out_are_named_until_the_page_took_it);
    RUN(the_ina228_moves_only_on_a_page_that_is_read_and_takes_it);
    return test_summary("sense_pass");
}
