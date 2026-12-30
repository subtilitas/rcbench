/**
 * @file
 * @brief The panel's passes over the SENSE_MAP and SENSE pages (sense_pass.h)
 *        against the IOmcu's own pages, frame by frame over a link port: the
 *        port's `between` after each exchange, and the order of the two pages
 *        when an INA3221 part and the INA228 change addresses in one edit.
 *
 * Cases:
 * - the_port_runs_its_own_work_after_every_exchange
 * - a_part_takes_the_address_the_ina228_leaves
 * - the_ina228_takes_the_address_a_part_leaves
 * - the_ina228_and_a_part_swap_addresses
 * - no_change_of_addresses_and_pins_is_refused_or_waits_for_ever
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

/* One exchange over the frames of the bus, 1ms long. */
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
    CHECK(link_dev_dispatch(&rig.dev, &in, &ans, rig.now));
    rig.writes += in.op == LINK_OP_WRITE ? 1u : 0u;
    rig.nacks += ans.op == LINK_OP_NACK ? 1u : 0u;
    const size_t n = link_can_encode(&ans, f, LINK_CAN_MAX_FRAMES);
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

/* sense_map_service() and sense_link_service() on a bench at rest. */
static void polls(unsigned n)
{
    while (n-- > 0u) {
        sense_map_pass(&rig.ml, &rig.sl, &rig.map, &rig.want, true, &rig.host,
                       &k_port);
        sense_link_pass(&rig.sl, &rig.want, true, &rig.host, &k_port);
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

int main(void)
{
    RUN(the_port_runs_its_own_work_after_every_exchange);
    RUN(a_part_takes_the_address_the_ina228_leaves);
    RUN(the_ina228_takes_the_address_a_part_leaves);
    RUN(the_ina228_and_a_part_swap_addresses);
    RUN(no_change_of_addresses_and_pins_is_refused_or_waits_for_ever);
    return test_summary("sense_pass");
}
