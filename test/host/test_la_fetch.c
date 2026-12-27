/**
 * @file
 * @brief A logic analyser capture fetched for the card and saved there: the
 *         sequencer (shared/la_sr/la_get.c) over la_xfer.c against the IOmcu's
 *         pages (la_page.c), then la_save.c on a card in memory (fm_fake.h).
 *
 * The failures under test: a fetch that goes on while the bench arms; a
 * fetch that sends exchanges while the link is down; a lost link that ends
 * the fetch instead of carrying on from the last good block, or one that
 * is waited for without end; a capture replaced mid-way and saved anyway;
 * a save that leaves a file of the name, or a ".NEW", on a full card or
 * after a failed sidecar; a number that overwrites a capture already on
 * the card; a sidecar that names the wrong counts.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "base_crc32.h"
#include "link_window.h"
#include "card_tree.h"
#include "fm_fake.h"
#include "la_fmt.h"
#include "la_get.h"
#include "la_page.h"
#include "la_save.h"
#include "la_sr_rd.h"
#include "la_xfer.h"
#include "link_crc.h"
#include "link_page_ids.h"
#include "link_pages_la.h"

/** @brief A fixed time for the files: 2026-12-08 00:00:00 UTC. */
#define MTIME 1796688000

/** @brief Events of the edge capture: 10,000 bytes, 162 blocks. */
#define EVENTS 2000u
/** @brief Its bytes. */
#define BYTES (EVENTS * LA_EVENT_BYTES)

/* ------------------------------------------------------------ the source */

typedef struct {
    la_src_status_t st;
    uint8_t         data[BYTES];
} fake_t;

static fake_t g_src;

// cppcheck-suppress constParameterCallback
static void src_status(void *ctx, la_src_status_t *out)
{
    *out = ((const fake_t *)ctx)->st;
}

// cppcheck-suppress constParameterCallback
static uint32_t src_read(void *ctx, uint32_t off, uint8_t *dst, uint32_t n)
{
    const fake_t *s = (const fake_t *)ctx;
    if (off >= s->st.bytes) {
        return 0u;
    }
    if (n > s->st.bytes - off) {
        n = s->st.bytes - off;
    }
    memcpy(dst, &s->data[off], n);
    return n;
}

static link_la_ref_t src_arm(void *ctx, const la_req_t *req, la_err_t *err,
                             uint8_t *gpio)
{
    fake_t *s = (fake_t *)ctx;
    (void)req;
    (void)err;
    (void)gpio;
    s->st.state = LINK_LA_WAIT;
    s->st.bytes = 0u;
    s->st.count = 0u;
    ++s->st.gen;
    return LINK_LA_REF_NONE;
}

static void src_stop(void *ctx, link_la_end_t why)
{
    fake_t *s = (fake_t *)ctx;
    s->st.state = LINK_LA_DONE;
    s->st.end = why;
}

static void src_clear(void *ctx)
{
    fake_t *s = (fake_t *)ctx;
    s->st.state = LINK_LA_IDLE;
    s->st.bytes = 0u;
}

static const la_src_t k_src = { src_status, src_read, src_arm, src_stop,
                                src_clear, &g_src };

/* Stamps and states of the edge capture, kept for the read-back. */
static uint32_t g_stamp[EVENTS];
static uint8_t  g_state[EVENTS];

/* An edge capture of GP13 and GP14 in a span of 3 from GP13, held. */
static void hold_edge(uint16_t gen)
{
    uint32_t t = 0xFFFF0000u;   /* the stamps wrap part way */
    uint8_t v = 0u;
    uint32_t lcg = 99u;
    for (uint32_t i = 0u; i < EVENTS; i++) {
        g_stamp[i] = t;
        g_state[i] = v;
        lcg = lcg * 1103515245u + 12345u;
        t += 2u + (lcg >> 20) % 60u;
        v ^= (uint8_t)(1u << ((lcg >> 8) % 3u));
    }
    uint32_t *stamps = la_edge_stamps(g_src.data);
    uint8_t *states = la_edge_states(g_src.data, EVENTS);
    for (uint32_t i = 0u; i < EVENTS; i++) {
        stamps[i] = g_stamp[i];
        states[i] = g_state[i];
    }
    g_src.st.state = LINK_LA_DONE;
    g_src.st.format = LINK_LA_FMT_EDGE;
    g_src.st.end = LINK_LA_END_FULL;
    g_src.st.span_base = 13u;
    g_src.st.span_width = 3u;
    g_src.st.mask = 0x3u;
    g_src.st.rate_hz = 1000000u;
    g_src.st.count = EVENTS;
    g_src.st.trig = 17u;
    g_src.st.bytes = BYTES;
    g_src.st.crc = base_crc32_small(0u, g_src.data, BYTES);
    g_src.st.gen = gen;
    g_src.st.flags = LINK_LC_F_SOURCE;
}

/* A raw capture of 4 bits a sample: 5,001 samples of GP2. */
static void hold_raw(void)
{
    const uint32_t n = 5001u;
    memset(g_src.data, 0, sizeof g_src.data);
    for (uint32_t k = 0u; k < n; k++) {
        la_raw_put(g_src.data, 4u, k, (uint8_t)((k / 7u) & 1u));
    }
    g_src.st.state = LINK_LA_DONE;
    g_src.st.format = LINK_LA_FMT_RAW4;
    g_src.st.end = LINK_LA_END_TIMEOUT;
    g_src.st.span_base = 2u;
    g_src.st.span_width = 1u;
    g_src.st.mask = 0x1u;
    g_src.st.rate_hz = 1000000u;
    g_src.st.count = n;
    g_src.st.trig = LINK_LA_NO_TRIG;
    g_src.st.bytes = (n + 1u) / 2u;
    g_src.st.crc = base_crc32_small(0u, g_src.data, g_src.st.bytes);
    g_src.st.gen = 3u;
}

/* ------------------------------------------------------------ the link */

static la_page_t g_page;
static la_gate_t g_gate;
static int       g_exchanges;
static int       g_lose_from;   /* every exchange from this on is lost */
static int       g_lose_until;  /* ... up to this one; -1 for good     */
static void    (*g_after)(int at);

static bool lost(void)
{
    const int at = g_exchanges++;
    if (g_after != NULL) {
        g_after(at);
    }
    return g_lose_from >= 0 && at >= g_lose_from
           && (g_lose_until < 0 || at < g_lose_until);
}

static la_link_t t_read(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                        uint16_t *regs)
{
    (void)ctx;
    if (lost() || !link_window_ok(off, count)) {
        return LA_LINK_LOST;
    }
    if (page == LINK_PAGE_LA_CTL) {
        la_page_ctl_read(&g_page, off, count, regs);
        return LA_LINK_OK;
    }
    if (page == LINK_PAGE_LA_DATA) {
        la_page_data_read(&g_page, off, count, regs);
        return LA_LINK_OK;
    }
    return LA_LINK_REFUSED;
}

static la_link_t t_write(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                         const uint16_t *regs)
{
    (void)ctx;
    if (lost() || !link_window_ok(off, count)) {
        return LA_LINK_LOST;
    }
    uint8_t nack = 1u;
    if (page == LINK_PAGE_LA_CTL) {
        nack = la_page_ctl_write(&g_page, off, count, regs, &g_gate);
    } else if (page == LINK_PAGE_LA_DATA) {
        nack = la_page_data_write(&g_page, off, count, regs);
    }
    return nack == 0u ? LA_LINK_OK : LA_LINK_REFUSED;
}

static const la_transport_t k_t = { t_read, t_write, NULL };

static void fresh(void)
{
    memset(&g_src, 0, sizeof g_src);
    la_page_init(&g_page, &k_src);
    g_gate.armed = false;
    g_gate.update = false;
    g_exchanges = 0;
    g_lose_from = -1;
    g_lose_until = -1;
    g_after = NULL;
    hold_edge(1u);
}

/* ------------------------------------------------------------ the fetch */

static uint8_t g_buf[BYTES + 64u];

static bool get_begin(la_get_t *g)
{
    la_ctl_t c;
    memset(g_buf, 0xEE, sizeof g_buf);
    if (la_xfer_status(&k_t, &c) != LA_LINK_OK) {
        return false;
    }
    return la_get_begin(g, &c, g_buf, sizeof g_buf);
}

/* Steps of @p per blocks, 20ms apart, the link up, until the fetch ends. */
static la_get_state_t run(la_get_t *g, unsigned per, uint32_t *now)
{
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = *now };
    la_get_state_t st = g->state;
    for (int i = 0; i < 5000 && (st == LA_GET_RUN || st == LA_GET_WAIT);
         ++i) {
        in.now_ms = *now;
        st = la_get_step(g, &k_t, &in, per);
        *now += 20u;
    }
    return st;
}

TEST_CASE(a_capture_is_fetched_a_slice_at_a_time)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    CHECK_EQ(g.state, LA_GET_RUN);
    CHECK_EQ(g.f.ctl.blocks, 162u);
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 0u };
    /* A step asks for the blocks it is given: 5 blocks, each its number
     * written and its registers read. */
    const int before = g_exchanges;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 5u), LA_GET_RUN);
    CHECK_EQ(g_exchanges - before, 10);
    CHECK_EQ(la_get_blocks(&g), 5u);
    uint32_t now = 0u;
    CHECK_EQ(run(&g, 5u, &now), LA_GET_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    CHECK_EQ(la_get_blocks(&g), 162u);
    CHECK_STR_EQ(la_get_why(&g), "");
    la_sr_cap_t c;
    CHECK(la_get_cap(&g, &c));
    CHECK_EQ(c.fmt, LA_SR_FMT_EDGE);
    CHECK_EQ(c.span_base, 13u);
    CHECK_EQ(c.mask, 0x3u);
    CHECK_EQ(c.count, EVENTS);
    CHECK_EQ(c.bytes, BYTES);
    CHECK(c.data == g_buf);
    /* Done stays done, and a stop does not undo it. */
    la_get_stop(&g);
    CHECK_EQ(la_get_step(&g, &k_t, &in, 5u), LA_GET_DONE);
}

TEST_CASE(the_bench_arming_stops_the_fetch)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 0u };
    CHECK_EQ(la_get_step(&g, &k_t, &in, 3u), LA_GET_RUN);
    in.armed = true;
    const int before = g_exchanges;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 3u), LA_GET_FAILED);
    /* Not one exchange more: the link is the arm's. */
    CHECK_EQ(g_exchanges, before);
    CHECK_EQ(g.end, LA_GET_ARMED);
    CHECK_STR_EQ(la_get_why(&g), "the bench is ARMED");
    la_sr_cap_t c;
    CHECK(!la_get_cap(&g, &c));
    /* An arm while it waits for the link stops it as well. */
    fresh();
    CHECK(get_begin(&g));
    in.armed = false;
    in.link_up = false;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 3u), LA_GET_WAIT);
    in.armed = true;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 3u), LA_GET_FAILED);
    CHECK_EQ(g.end, LA_GET_ARMED);
}

static void arm_la_at_40(int at)
{
    if (at == 40) {
        la_req_t r;
        la_req_default(&r);
        la_err_t e;
        uint8_t gpio;
        (void)src_arm(&g_src, &r, &e, &gpio);
    }
}

TEST_CASE(an_arm_of_the_analyser_mid_way_is_not_saved)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    g_after = arm_la_at_40;
    uint32_t now = 0u;
    CHECK_EQ(run(&g, 4u, &now), LA_GET_FAILED);
    CHECK_EQ(g.end, LA_GET_FETCH);
    CHECK(la_get_why(&g)[0] != '\0');
    la_sr_cap_t c;
    CHECK(!la_get_cap(&g, &c));
}

TEST_CASE(a_link_down_sends_nothing_and_waits)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 100u };
    CHECK_EQ(la_get_step(&g, &k_t, &in, 10u), LA_GET_RUN);
    in.link_up = false;
    const int before = g_exchanges;
    for (int i = 0; i < 20; ++i) {
        in.now_ms += 50u;
        CHECK_EQ(la_get_step(&g, &k_t, &in, 10u), LA_GET_WAIT);
    }
    CHECK_EQ(g_exchanges, before);
    CHECK_EQ(g.waits, 1u);
    in.link_up = true;
    uint32_t now = in.now_ms;
    CHECK_EQ(run(&g, 10u, &now), LA_GET_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
}

TEST_CASE(a_lost_link_resumes_from_the_last_good_block)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    /* Exchanges 60 to 79 are lost: the fetch runs out of tries on one
     * block, waits, and carries on once the link is up. */
    g_lose_from = 60;
    g_lose_until = 80;
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 0u };
    la_get_state_t st = LA_GET_RUN;
    for (int i = 0; i < 40 && st == LA_GET_RUN; ++i) {
        st = la_get_step(&g, &k_t, &in, 4u);
        in.now_ms += 20u;
    }
    CHECK_EQ(st, LA_GET_WAIT);
    CHECK_EQ(g.waits, 1u);
    const uint32_t at = g.f.at;
    CHECK(at > 0u);
    /* The poll takes the link down and finds it again. */
    in.link_up = false;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 4u), LA_GET_WAIT);
    in.link_up = true;
    uint32_t now = in.now_ms + 20u;
    CHECK_EQ(run(&g, 4u, &now), LA_GET_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    CHECK(g.f.lost >= LA_FETCH_TRIES);
}

TEST_CASE(a_link_that_stays_lost_ends_the_fetch)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    la_get_in_t in = { .link_up = false, .armed = false, .now_ms = 5000u };
    CHECK_EQ(la_get_step(&g, &k_t, &in, 4u), LA_GET_WAIT);
    in.now_ms += LA_GET_WAIT_MS;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 4u), LA_GET_WAIT);
    in.now_ms += 1u;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 4u), LA_GET_FAILED);
    CHECK_EQ(g.end, LA_GET_LINK);
    CHECK_STR_EQ(la_get_why(&g), "the link stayed lost");
}

TEST_CASE(a_link_lost_again_and_again_ends_the_fetch)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 0u };
    for (unsigned i = 0u; i < LA_GET_RESUMES; i++) {
        in.link_up = false;
        CHECK_EQ(la_get_step(&g, &k_t, &in, 1u), LA_GET_WAIT);
        in.link_up = true;
        CHECK_EQ(la_get_step(&g, &k_t, &in, 1u), LA_GET_RUN);
    }
    in.link_up = false;
    CHECK_EQ(la_get_step(&g, &k_t, &in, 1u), LA_GET_FAILED);
    CHECK_EQ(g.end, LA_GET_LINK);
}

TEST_CASE(stop_and_nothing_to_fetch)
{
    fresh();
    la_get_t g = { 0 };
    CHECK(get_begin(&g));
    la_get_stop(&g);
    CHECK_EQ(g.state, LA_GET_FAILED);
    CHECK_EQ(g.end, LA_GET_STOPPED);
    CHECK_STR_EQ(la_get_why(&g), "stopped");
    la_get_in_t in = { .link_up = true, .armed = false, .now_ms = 0u };
    CHECK_EQ(la_get_step(&g, &k_t, &in, 1u), LA_GET_FAILED);
    /* No capture held. */
    src_clear(&g_src);
    CHECK(!get_begin(&g));
    CHECK_EQ(g.end, LA_GET_NOTHING);
    CHECK_STR_EQ(la_get_why(&g), "no capture is held");
    /* A capture longer than the buffer. */
    hold_edge(2u);
    la_ctl_t c;
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK(!la_get_begin(&g, &c, g_buf, 100u));
    CHECK(!la_get_begin(&g, NULL, g_buf, sizeof g_buf));
    CHECK(!la_get_begin(NULL, &c, g_buf, sizeof g_buf));
    CHECK_EQ(la_get_step(NULL, &k_t, &in, 1u), LA_GET_FAILED);
    CHECK_EQ(la_get_blocks(NULL), 0u);
    CHECK_STR_EQ(la_get_why(NULL), "");
    la_get_stop(NULL);
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_NONE), "none");
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_FULL), "full");
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_STOP), "stop");
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_ARMED), "armed");
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_TIMEOUT), "timeout");
    CHECK_STR_EQ(la_get_end_word(LINK_LA_END_PIN), "pin");
    CHECK_STR_EQ(la_get_end_word((link_la_end_t)99), "?");
}

/* ------------------------------------------------------------ the save */

static la_sr_edge_t g_scratch[EVENTS];
static uint8_t      g_chunk[4096];
static la_sr_t      g_w;

/* A fetch run to its end, and a save of it on @p card. */
static void fetched(la_get_t *g)
{
    CHECK(get_begin(g));
    uint32_t now = 0u;
    CHECK_EQ(run(g, 8u, &now), LA_GET_DONE);
}

static la_save_t save_of(const la_get_t *g, const fm_io_t *io,
                         const la_sr_comp_t *comp)
{
    la_save_t s;
    memset(&s, 0, sizeof s);
    s.io = io;
    CHECK(la_get_cap(g, &s.cap));
    s.board = "rbmod carrier";
    s.iomcu = "0.24.0";
    s.trig = (g->f.ctl.trig == LINK_LA_NO_TRIG) ? LA_SAVE_NO_TRIG
                                                : g->f.ctl.trig;
    s.end = la_get_end_word(g->f.ctl.end);
    s.overflow = (g->f.ctl.flags & LINK_LC_F_OVERFLOW) != 0u;
    s.crc = g->f.ctl.crc;
    s.blocks = g->f.blocks_read;
    s.refetched = g->f.blocks_read - g->f.ctl.blocks;
    s.links_lost = g->waits;
    s.mtime = MTIME;
    s.scratch = g_scratch;
    s.scratch_n = EVENTS;
    s.chunk = g_chunk;
    s.chunk_size = sizeof g_chunk;
    s.comp = comp;
    s.w = &g_w;
    return s;
}

/* The text of file @p path on the card, terminated, or "". */
static const char *text_of(const fk_card_t *card, const char *path)
{
    static char buf[2048];
    const fk_node_t *n = fk_get(card, path);
    buf[0] = '\0';
    if (n != NULL && n->size < sizeof buf) {
        memcpy(buf, n->data, n->size);
        buf[n->size] = '\0';
    }
    return buf;
}

TEST_CASE(a_fetched_capture_is_saved_and_reads_back)
{
    fresh();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    zc_t z;
    la_sr_comp_t comp;
    zc_init(&z, &comp);
    la_save_t s = save_of(&g, &io, &comp);
    la_save_out_t out;
    CHECK_EQ(la_save_run(&s, &out), FM_OK);
    zc_free(&z);
    CHECK_EQ(out.number, 1u);
    CHECK_STR_EQ(out.sr, "BENCH/LA/LA001.SR");
    CHECK_STR_EQ(out.txt, "BENCH/LA/LA001.TXT");
    const fk_node_t *sr = fk_get(&card, out.sr);
    CHECK(sr != NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR.NEW") == NULL);
    CHECK_EQ(fk_open_files(&card), 0);
    CHECK_EQ(card.holds, 0);
    if (sr != NULL) {
        CHECK_EQ((uint64_t)sr->size, out.bytes);
        /* The samples, read back through zlib, against the events. */
        sink_t back;
        sink_init(&back);
        CHECK_EQ(sink_put(&back, sr->data, sr->size), 0);
        rd_t rd;
        size_t n = 0u;
        uint8_t *got = rd_samples(&back, &rd, &n);
        CHECK_EQ((uint64_t)n, out.info.samples);
        uint32_t e = 0u;
        uint64_t te = 0u;
        for (size_t j = 0u; got != NULL && j < n; j++) {
            while (e + 1u < EVENTS
                   && te + (uint32_t)(g_stamp[e + 1u] - g_stamp[e]) <= j) {
                te += (uint32_t)(g_stamp[e + 1u] - g_stamp[e]);
                e++;
            }
            if (got[j] != (g_state[e] & 0x3u)) {
                T_FAIL("sample %zu: %u, event %u holds %u", j, got[j], e,
                       g_state[e] & 0x3u);
                break;
            }
        }
        free(got);
        rd_free(&rd);
        free(back.b);
    }
    const char *t = text_of(&card, out.txt);
    CHECK(strstr(t, "file: LA001.SR\n") != NULL);
    CHECK(strstr(t, "board: rbmod carrier\n") != NULL);
    CHECK(strstr(t, "iomcu: 0.24.0\n") != NULL);
    CHECK(strstr(t, "layout: edge\n") != NULL);
    CHECK(strstr(t, "pins: GP13,GP14\n") != NULL);
    CHECK(strstr(t, "stamp clock: 1000000Hz\n") != NULL);
    CHECK(strstr(t, "events: 2000\n") != NULL);
    CHECK(strstr(t, "trigger: event 17\n") != NULL);
    CHECK(strstr(t, "end: full\n") != NULL);
    CHECK(strstr(t, "overflow: no\n") != NULL);
    char line[96];
    snprintf(line, sizeof line, "capture: 10000 bytes, CRC-32 0x%08X, "
             "checked\n", (unsigned)g_src.st.crc);
    CHECK(strstr(t, line) != NULL);
    snprintf(line, sizeof line, "changes: %u kept, %u of unselected pins "
             "dropped, 0 on a shared stamp\n", (unsigned)out.info.edges,
             (unsigned)out.info.dropped);
    CHECK(strstr(t, line) != NULL);
    CHECK_EQ(out.info.edges + out.info.dropped, EVENTS - 1u);
    CHECK(out.info.dropped > 0u);
    CHECK(strstr(t, "fetch: 162 blocks, 0 asked again, 0 links lost\n")
          != NULL);
    fk_free(&card);
}

TEST_CASE(a_raw_capture_is_saved_with_its_sample_rate)
{
    fresh();
    hold_raw();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    la_save_t s = save_of(&g, &io, NULL);
    la_save_out_t out;
    CHECK_EQ(la_save_run(&s, &out), FM_OK);
    CHECK_EQ(out.info.samples, 5001u);
    const char *t = text_of(&card, out.txt);
    CHECK(strstr(t, "layout: raw 4-bit\n") != NULL);
    CHECK(strstr(t, "pins: GP2\n") != NULL);
    CHECK(strstr(t, "sample rate: 1000000Hz\n") != NULL);
    CHECK(strstr(t, "samples: 5001\n") != NULL);
    CHECK(strstr(t, "trigger: none\n") != NULL);
    CHECK(strstr(t, "end: timeout\n") != NULL);
    CHECK(strstr(t, "changes:") == NULL);
    fk_free(&card);
}

TEST_CASE(the_number_follows_the_folder)
{
    fresh();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    unsigned n = 0u;
    CHECK_EQ(la_save_next(&io, &n), FM_OK);
    CHECK_EQ(n, 1u);
    fk_file(&card, "BENCH/LA/LA007.SR", NULL, 10u);
    fk_file(&card, "BENCH/LA/la012.txt", NULL, 10u);
    fk_file(&card, "BENCH/LA/LA99X.SR", NULL, 10u);
    fk_file(&card, "BENCH/LA/NOTES.TXT", NULL, 10u);
    fk_dir(&card, "BENCH/LA/LA500.SR");   /* a folder: not a capture */
    CHECK_EQ(la_save_next(&io, &n), FM_OK);
    CHECK_EQ(n, 13u);
    /* A ".NEW" a power cut left under the next name goes. */
    fk_file(&card, "BENCH/LA/LA013.SR.NEW", NULL, 10u);
    la_save_t s = save_of(&g, &io, NULL);
    la_save_out_t out;
    CHECK_EQ(la_save_run(&s, &out), FM_OK);
    CHECK_STR_EQ(out.sr, "BENCH/LA/LA013.SR");
    CHECK(fk_get(&card, "BENCH/LA/LA013.SR.NEW") == NULL);
    CHECK(fk_holds_pattern(&card, "BENCH/LA/LA007.SR", "BENCH/LA/LA007.SR",
                           10u));
    /* The last number, and past it the folder is full. */
    fk_file(&card, "BENCH/LA/LA999.SR", NULL, 1u);
    CHECK_EQ(la_save_next(&io, &n), FM_OK);
    CHECK_EQ(n, LA_SAVE_NUMBER_MAX + 1u);
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_FULL);
    fk_free(&card);
    /* A name of more digits counts as past the last. */
    fk_init(&card);
    const fm_io_t io2 = fk_io(&card);
    fk_file(&card, "BENCH/LA/LA123456.TXT", NULL, 1u);
    CHECK_EQ(la_save_next(&io2, &n), FM_OK);
    CHECK_EQ(n, LA_SAVE_NUMBER_MAX + 1u);
    fk_free(&card);
}

TEST_CASE(a_full_card_leaves_no_file)
{
    fresh();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    card.free_bytes = 5000u;   /* the capture stored takes more */
    la_save_t s = save_of(&g, &io, NULL);
    la_save_out_t out;
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_FULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR") == NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR.NEW") == NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.TXT") == NULL);
    CHECK_EQ(fk_open_files(&card), 0);
    CHECK_EQ(card.holds, 0);
    fk_free(&card);
}

TEST_CASE(a_failed_sidecar_takes_the_capture_with_it)
{
    fresh();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    la_save_t s = save_of(&g, &io, NULL);
    /* Opens: the capture's ".NEW", then the sidecar's. */
    fk_fail(&card, FK_OPEN, 2, FM_ERR_FULL);
    la_save_out_t out;
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_FULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR") == NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.TXT") == NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.TXT.NEW") == NULL);
    /* A rename that fails leaves no ".NEW". */
    fk_fail(&card, FK_RENAME, 1, FM_ERR_IO);
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_IO);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR.NEW") == NULL);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR") == NULL);
    /* A sync that fails, the same. */
    fk_fail(&card, FK_SYNC, 1, FM_ERR_IO);
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_IO);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR.NEW") == NULL);
    CHECK_EQ(fk_open_files(&card), 0);
    fk_free(&card);
}

TEST_CASE(no_card_a_pulled_card_and_bad_arguments)
{
    fresh();
    la_get_t g = { 0 };
    fetched(&g);
    fk_card_t card;
    fk_init(&card);
    const fm_io_t io = fk_io(&card);
    la_save_t s = save_of(&g, &io, NULL);
    la_save_out_t out;
    /* Pulled part way through the capture's writes. */
    fk_fail(&card, FK_WRITE, 2, FM_ERR_CARD_GONE);
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_CARD_GONE);
    CHECK_EQ(fk_open_files(&card), 0);
    CHECK_EQ(card.holds, 0);
    /* No card. */
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_NO_CARD);
    unsigned n = 0u;
    CHECK_EQ(la_save_next(&io, &n), FM_ERR_NO_CARD);
    CHECK_EQ(la_save_next(NULL, &n), FM_ERR_ARG);
    fk_free(&card);
    /* A file holds the folder's name. */
    fk_init(&card);
    fk_file(&card, "BENCH/LA", NULL, 3u);
    const fm_io_t io1 = fk_io(&card);
    s = save_of(&g, &io1, NULL);
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_NAME);
    fk_free(&card);
    /* A save that names no buffer. */
    fk_init(&card);
    const fm_io_t io2 = fk_io(&card);
    s = save_of(&g, &io2, NULL);
    s.chunk = NULL;
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_ARG);
    CHECK_EQ(la_save_run(NULL, &out), FM_ERR_ARG);
    /* A capture the archive refuses: an edge capture without room for its
     * events.  Nothing is left. */
    s = save_of(&g, &io2, NULL);
    s.scratch_n = 10u;
    CHECK_EQ(la_save_run(&s, &out), FM_ERR_IO);
    CHECK_EQ(out.sr_err, LA_SR_ARG);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR") == NULL);
    /* And the out pointer may be NULL. */
    s = save_of(&g, &io2, NULL);
    CHECK_EQ(la_save_run(&s, NULL), FM_OK);
    CHECK(fk_get(&card, "BENCH/LA/LA001.SR") != NULL);
    fk_free(&card);
}

int main(void)
{
    RUN(a_capture_is_fetched_a_slice_at_a_time);
    RUN(the_bench_arming_stops_the_fetch);
    RUN(an_arm_of_the_analyser_mid_way_is_not_saved);
    RUN(a_link_down_sends_nothing_and_waits);
    RUN(a_lost_link_resumes_from_the_last_good_block);
    RUN(a_link_that_stays_lost_ends_the_fetch);
    RUN(a_link_lost_again_and_again_ends_the_fetch);
    RUN(stop_and_nothing_to_fetch);
    RUN(a_fetched_capture_is_saved_and_reads_back);
    RUN(a_raw_capture_is_saved_with_its_sample_rate);
    RUN(the_number_follows_the_folder);
    RUN(a_full_card_leaves_no_file);
    RUN(a_failed_sidecar_takes_the_capture_with_it);
    RUN(no_card_a_pulled_card_and_bad_arguments);
    return test_summary("la_fetch");
}
