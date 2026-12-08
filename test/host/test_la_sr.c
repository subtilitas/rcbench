/*
 * A logic analyser capture as a sigrok `.sr` file (shared/la_sr).
 *
 * The failures under test: a sample that reads back different from the
 * one written, a chunk boundary that drops or doubles a sample, an edge
 * that lands on the wrong sample or shares one with the next, metadata
 * sigrok does not read as written, a capture past 64MiB written instead
 * of refused, a sink or compressor failure that ends in an archive that
 * looks whole.
 *
 * Every archive is read back here by a ZIP reader of the test's own and
 * zlib's inflate, sample by sample, each entry's CRC-32 and sizes held to
 * its central directory header and its data descriptor.  Some archives go
 * to LA_SR_OUT_DIR as well; check_la_sr.py opens them with Python's
 * zipfile.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* next_in as a pointer to const: the input needs no cast. */
#define ZLIB_CONST
#include <zlib.h>

#include "greatest.h"

#include "la_sr.h"

#ifndef LA_SR_OUT_DIR
#define LA_SR_OUT_DIR "la_sr_out"
#endif

/** @brief A fixed time for the entries: 2026-12-08 00:00:00 UTC. */
#define MTIME 1796688000

/* ------------------------------------------------------------ the sink */

/** @brief Bytes in memory, failing once @c fail_at bytes are written. */
typedef struct {
    uint8_t *b;
    size_t   n;
    size_t   cap;
    size_t   fail_at;
} sink_t;

static int sink_put(void *ctx, const void *data, size_t n)
{
    sink_t *s = (sink_t *)ctx;
    if (n > s->fail_at - s->n) {
        return -1;
    }
    if (s->n + n > s->cap) {
        size_t cap = (s->cap == 0u) ? 4096u : s->cap;
        while (cap < s->n + n) {
            cap *= 2u;
        }
        REQUIRE_REALLOC(s->b, cap);
        s->cap = cap;
    }
    memcpy(s->b + s->n, data, n);
    s->n += n;
    return 0;
}

static void sink_init(sink_t *s)
{
    memset(s, 0, sizeof *s);
    s->fail_at = SIZE_MAX;
}

/* ------------------------------------------------------------ zlib */

/** @brief zlib as the compressor; fails a begin or a run on request. */
typedef struct {
    z_stream z;
    bool     init;
    int      begins;
    int      runs;
    int      fail_begin;  /**< the begin that fails, 1 for the first; 0 none */
    int      fail_run;    /**< the run that fails, 1 for the first; 0 none   */
} zc_t;

static int zc_begin(void *ctx)
{
    zc_t *c = (zc_t *)ctx;
    if (++c->begins == c->fail_begin) {
        return -1;
    }
    if (c->init) {
        return (deflateReset(&c->z) == Z_OK) ? 0 : -1;
    }
    memset(&c->z, 0, sizeof c->z);
    c->init = true;
    return (deflateInit2(&c->z, 6, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY)
            == Z_OK) ? 0 : -1;
}

static int zc_run(void *ctx, const uint8_t *in, size_t n, bool last,
                  la_sr_put_fn put, void *put_ctx)
{
    zc_t *c = (zc_t *)ctx;
    if (++c->runs == c->fail_run) {
        return -1;
    }
    uint8_t buf[16384];
    c->z.next_in = in;
    c->z.avail_in = (uInt)n;
    for (;;) {
        c->z.next_out = buf;
        c->z.avail_out = sizeof buf;
        const int r = deflate(&c->z, last ? Z_FINISH : Z_NO_FLUSH);
        if (r == Z_STREAM_ERROR) {
            return -1;
        }
        const size_t got = sizeof buf - c->z.avail_out;
        if (got > 0u && put(put_ctx, buf, got) != 0) {
            return -1;
        }
        if (last ? (r == Z_STREAM_END)
                 : (c->z.avail_in == 0u && c->z.avail_out > 0u)) {
            return 0;
        }
    }
}

static void zc_init(zc_t *c, la_sr_comp_t *comp)
{
    memset(c, 0, sizeof *c);
    comp->begin = zc_begin;
    comp->run = zc_run;
    comp->ctx = c;
}

static void zc_free(zc_t *c)
{
    if (c->init) {
        (void)deflateEnd(&c->z);
    }
}

/* ------------------------------------------------------------ the reader */

/** @brief One entry as read back. */
typedef struct {
    char     name[32];
    uint16_t method;
    uint8_t *data;   /**< uncompressed */
    size_t   usize;
} rd_entry_t;

typedef struct {
    rd_entry_t e[24];
    unsigned   n;
} rd_t;

static uint32_t get16(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8); }
static uint32_t get32(const uint8_t *p)
{
    return get16(p) | (get16(p + 2) << 16);
}

static void rd_free(rd_t *r)
{
    for (unsigned i = 0u; i < r->n; i++) {
        free(r->e[i].data);
    }
    r->n = 0u;
}

/**
 * @brief Inflate or copy one entry's bytes.
 * @return NULL, or what is wrong.
 */
static const char *rd_data(rd_entry_t *e, const uint8_t *src, uint32_t csize,
                           uint32_t usize, uint32_t crc)
{
    e->data = malloc((size_t)usize + 1u);
    REQUIRE_ALLOC(e->data);
    e->usize = usize;
    if (e->method == 0u) {
        if (csize != usize) {
            return "stored sizes differ";
        }
        memcpy(e->data, src, usize);
    } else if (e->method == 8u) {
        z_stream z;
        memset(&z, 0, sizeof z);
        if (inflateInit2(&z, -15) != Z_OK) {
            return "inflateInit2";
        }
        z.next_in = src;
        z.avail_in = csize;
        z.next_out = e->data;
        z.avail_out = usize + 1u;
        const int r = inflate(&z, Z_FINISH);
        const bool ok = r == Z_STREAM_END && z.total_out == usize
                        && z.total_in == csize;
        (void)inflateEnd(&z);
        if (!ok) {
            return "inflate";
        }
    } else {
        return "method";
    }
    if ((uint32_t)crc32(0L, e->data, usize) != crc) {
        return "CRC";
    }
    return NULL;
}

/**
 * @brief Read an archive back: the end record, every central header, each
 *        local header and data descriptor; the entries back to back.
 * @return NULL, or what is wrong.
 */
static const char *rd_archive(const uint8_t *z, size_t len, rd_t *r)
{
    memset(r, 0, sizeof *r);
    if (len < 22u) {
        return "short";
    }
    const uint8_t *end = z + len - 22u;
    if (get32(end) != 0x06054b50u) {
        return "end record";
    }
    const uint32_t n = get16(end + 10);
    const uint32_t cd_bytes = get32(end + 12);
    const uint32_t cd_at = get32(end + 16);
    if (get16(end + 8) != n || (size_t)cd_at + cd_bytes != len - 22u
        || n > 24u) {
        return "end record values";
    }
    const uint8_t *c = z + cd_at;
    uint32_t next_local = 0u;
    for (uint32_t i = 0u; i < n; i++) {
        rd_entry_t *e = &r->e[r->n++];
        if (get32(c) != 0x02014b50u || get16(c + 30) != 0u
            || get16(c + 32) != 0u || get16(c + 8) != 0x0808u) {
            return "central header";
        }
        e->method = (uint16_t)get16(c + 10);
        const uint32_t crc = get32(c + 16);
        const uint32_t csize = get32(c + 20);
        const uint32_t usize = get32(c + 24);
        const uint32_t nl = get16(c + 28);
        const uint32_t off = get32(c + 42);
        if (nl >= sizeof e->name || off != next_local) {
            return "central name or offset";
        }
        memcpy(e->name, c + 46, nl);
        e->name[nl] = '\0';
        const uint8_t *l = z + off;
        if (get32(l) != 0x04034b50u || get16(l + 6) != 0x0808u
            || get16(l + 8) != e->method || get16(l + 26) != nl
            || get16(l + 28) != 0u || memcmp(l + 30, e->name, nl) != 0) {
            return "local header";
        }
        const uint8_t *data = l + 30u + nl;
        const uint8_t *d = data + csize;
        if (get32(d) != 0x08074b50u || get32(d + 4) != crc
            || get32(d + 8) != csize || get32(d + 12) != usize) {
            return "data descriptor";
        }
        next_local = (uint32_t)(d + 16 - z);
        const char *err = rd_data(e, data, csize, usize, crc);
        if (err != NULL) {
            return err;
        }
        c += 46u + nl;
    }
    if (next_local != cd_at || c != end) {
        return "entries not back to back";
    }
    return NULL;
}

/**
 * @brief Read @p s back and check `version` and the chunk names.
 * @return The samples, concatenated, malloc'ed; their count in @p n.
 */
static uint8_t *rd_samples(const sink_t *s, rd_t *r, size_t *n)
{
    const char *err = rd_archive(s->b, s->n, r);
    if (err != NULL) {
        T_FAIL("archive: %s", err);
        *n = 0u;
        return NULL;
    }
    CHECK(r->n >= 3u);
    CHECK_STR_EQ(r->e[0].name, "version");
    CHECK_EQ(r->e[0].usize, 1u);
    CHECK_EQ(r->e[0].data[0], '2');
    CHECK_STR_EQ(r->e[1].name, "metadata");
    size_t total = 0u;
    for (unsigned i = 2u; i < r->n; i++) {
        char want[32];
        snprintf(want, sizeof want, "logic-1-%u", i - 1u);
        CHECK_STR_EQ(r->e[i].name, want);
        total += r->e[i].usize;
    }
    uint8_t *all = malloc(total + 1u);
    REQUIRE_ALLOC(all);
    size_t at = 0u;
    for (unsigned i = 2u; i < r->n; i++) {
        memcpy(all + at, r->e[i].data, r->e[i].usize);
        at += r->e[i].usize;
    }
    *n = total;
    return all;
}

static void save(const sink_t *s, const char *name)
{
    char path[256];
    snprintf(path, sizeof path, "%s/%s.sr", LA_SR_OUT_DIR, name);
    FILE *f = fopen(path, "wb");
    if (f == NULL || fwrite(s->b, 1u, s->n, f) != s->n) {
        T_FAIL("cannot write %s", path);
    }
    if (f != NULL) {
        fclose(f);
    }
}

/* ------------------------------------------------------------ helpers */

static const char *const NAMES8[8] = {
    "GP13 J1.2", "GP14 J1.3", "GP15", "GP16", "GP17", "GP18", "GP19",
    "GP20 J9 TAP",
};

static la_sr_info_t info_of(uint64_t hz, unsigned probes)
{
    la_sr_info_t i = { hz, probes, NAMES8, MTIME };
    return i;
}

static uint32_t g_lcg = 12345u;
static uint8_t rnd8(void)
{
    g_lcg = g_lcg * 1103515245u + 12345u;
    return (uint8_t)(g_lcg >> 16);
}

/** @brief An edge capture's samples, the rule in la_sr.h, one at a time. */
typedef struct {
    const la_sr_edges_t *e;
    uint32_t             div;
    size_t               k;      /**< the next edge   */
    uint64_t             i;      /**< the next sample */
    uint8_t              level;
} ref_t;

static uint8_t ref_next(ref_t *r)
{
    while (r->k < r->e->n
           && (r->e->edge[r->k].t - r->e->t_start) / r->div <= r->i) {
        r->level = r->e->edge[r->k++].level;
    }
    r->i++;
    return r->level;
}

/** @brief Open, write the edges at @p div, close; read back and compare. */
static void edges_round_trip(const la_sr_edges_t *e, uint32_t div,
                             unsigned probes, const char *save_as)
{
    sink_t s;
    sink_init(&s);
    zc_t zc;
    la_sr_comp_t comp;
    zc_init(&zc, &comp);
    la_sr_t w;
    const la_sr_info_t info = info_of(e->tick_hz / div, probes);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &comp), LA_SR_OK);
    CHECK_EQ(la_sr_edges(&w, e, div), LA_SR_OK);
    CHECK_EQ(la_sr_close(&w), LA_SR_OK);
    const uint64_t total = la_sr_edge_samples(e, div);
    rd_t r;
    const char *err = rd_archive(s.b, s.n, &r);
    if (err != NULL) {
        T_FAIL("archive: %s", err);
    }
    /* Chunk by chunk against the rule: no second copy of 64MiB. */
    ref_t ref = { e, div, 0u, 0u, e->level0 };
    uint64_t n = 0u;
    for (unsigned c = 2u; err == NULL && c < r.n; c++) {
        for (size_t j = 0u; j < r.e[c].usize; j++, n++) {
            const uint8_t want = ref_next(&ref);
            if (r.e[c].data[j] != want) {
                T_FAIL("sample %llu: got 0x%02x, want 0x%02x",
                       (unsigned long long)n, r.e[c].data[j], want);
                c = r.n;
                break;
            }
        }
    }
    CHECK_EQ(n, total);
    if (save_as != NULL) {
        save(&s, save_as);
    }
    rd_free(&r);
    zc_free(&zc);
    free(s.b);
}

/* ------------------------------------------------------------ cases */

TEST_CASE(raw_bytes_cross_chunks_and_read_back_through_zlib)
{
    const size_t n = 2u * LA_SR_CHUNK_BYTES + 1000u;
    uint8_t *data = malloc(n);
    REQUIRE_ALLOC(data);
    for (size_t i = 0u; i < n; i++) {
        /* Runs of a level, as a bus looks: deflate has something to find. */
        data[i] = (uint8_t)((i / 37u) % 5u == 0u ? rnd8() : (i >> 10));
    }
    sink_t s;
    sink_init(&s);
    zc_t zc;
    la_sr_comp_t comp;
    zc_init(&zc, &comp);
    la_sr_t w;
    const la_sr_info_t info = info_of(12000000u, 8u);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &comp), LA_SR_OK);
    /* Pieces that do not divide the chunk: the boundary falls mid-piece. */
    for (size_t at = 0u; at < n;) {
        const size_t m = (n - at < 99991u) ? n - at : 99991u;
        CHECK_EQ(la_sr_samples(&w, data + at, m), LA_SR_OK);
        at += m;
    }
    CHECK_EQ(la_sr_close(&w), LA_SR_OK);
    CHECK_EQ(zc.begins, 3);

    rd_t r;
    size_t got_n = 0u;
    uint8_t *got = rd_samples(&s, &r, &got_n);
    CHECK_EQ(r.n, 5u);
    CHECK_EQ(r.e[2].usize, LA_SR_CHUNK_BYTES);
    CHECK_EQ(r.e[3].usize, LA_SR_CHUNK_BYTES);
    CHECK_EQ(r.e[4].usize, 1000u);
    CHECK_EQ(r.e[0].method, 0u);
    CHECK_EQ(r.e[1].method, 0u);
    CHECK_EQ(r.e[2].method, 8u);
    CHECK_EQ(got_n, n);
    CHECK(got != NULL && got_n == n && memcmp(got, data, n) == 0);
    const char *meta =
        "[global]\nsigrok version=" LA_SR_SIGROK_VERSION "\n\n[device 1]\n"
        "capturefile=logic-1\ntotal probes=8\nsamplerate=12 MHz\n"
        "total analog=0\nprobe1=GP13 J1.2\nprobe2=GP14 J1.3\nprobe3=GP15\n"
        "probe4=GP16\nprobe5=GP17\nprobe6=GP18\nprobe7=GP19\n"
        "probe8=GP20 J9 TAP\nunitsize=1\n";
    CHECK_EQ(r.e[1].usize, strlen(meta));
    CHECK(r.e[1].usize == strlen(meta)
          && memcmp(r.e[1].data, meta, strlen(meta)) == 0);
    save(&s, "raw8");
    free(got);
    rd_free(&r);
    zc_free(&zc);
    free(s.b);
    free(data);
}

TEST_CASE(probe_1_alone_from_nibbles_stored)
{
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    const char *const one[1] = { "GP13" };
    const la_sr_info_t info = { 2289u, 1u, one, MTIME };
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    /* 7 nibbles, low first: 1 0 1 1 0 0 1. */
    const uint8_t packed[4] = { 0x01u, 0x11u, 0x00u, 0x01u };
    CHECK_EQ(la_sr_nibbles(&w, packed, 7u), LA_SR_OK);
    CHECK_EQ(la_sr_nibbles(&w, packed, 0u), LA_SR_OK);
    /* More than the fill buffer: 1,500 nibbles of 0..15. */
    uint8_t ramp[750];
    for (size_t i = 0u; i < sizeof ramp; i++) {
        ramp[i] = (uint8_t)((((2u * i + 1u) & 15u) << 4) | ((2u * i) & 15u));
    }
    CHECK_EQ(la_sr_nibbles(&w, ramp, 1500u), LA_SR_OK);
    CHECK_EQ(la_sr_close(&w), LA_SR_OK);

    rd_t r;
    size_t n = 0u;
    uint8_t *got = rd_samples(&s, &r, &n);
    CHECK_EQ(n, 1507u);
    CHECK_EQ(r.e[2].method, 0u);
    const uint8_t want[7] = { 1u, 0u, 1u, 1u, 0u, 0u, 1u };
    CHECK(got != NULL && n == 1507u && memcmp(got, want, 7u) == 0);
    for (size_t i = 0u; got != NULL && i < 1500u && i + 7u < n; i++) {
        if (got[7u + i] != (uint8_t)(i & 15u)) {
            T_FAIL("nibble %zu: got %u", i, got[7u + i]);
            break;
        }
    }
    const char *tail = "total probes=1\nsamplerate=2289 Hz\n"
                       "total analog=0\nprobe1=GP13\nunitsize=1\n";
    CHECK(r.e[1].usize > strlen(tail)
          && memcmp(r.e[1].data + r.e[1].usize - strlen(tail), tail,
                    strlen(tail)) == 0);
    save(&s, "nib1");
    free(got);
    rd_free(&r);
    free(s.b);
}

TEST_CASE(probe_8_carries_bit_7)
{
    la_sr_edge_t ed[4] = {
        { 10u, 0x80u }, { 11u, 0x00u }, { 500u, 0x80u }, { 999u, 0x00u },
    };
    const la_sr_edges_t e = { 1000000u, 0u, 1000u, 0x00u, ed, 4u };
    edges_round_trip(&e, 1u, 8u, "probe8");
}

TEST_CASE(the_rate_is_spelled_as_sigrok_spells_it)
{
    static const struct {
        uint64_t    hz;
        const char *text;
    } rates[] = {
        { 1000000000u, "samplerate=1 GHz\n" }, { 25000000u, "samplerate=25 MHz\n" },
        { 500000u, "samplerate=500 kHz\n" }, { 1500000u, "samplerate=1500 kHz\n" },
        { 2289u, "samplerate=2289 Hz\n" },
    };
    for (size_t i = 0u; i < sizeof rates / sizeof rates[0]; i++) {
        sink_t s;
        sink_init(&s);
        la_sr_t w;
        const la_sr_info_t info = info_of(rates[i].hz, 2u);
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
        CHECK_EQ(la_sr_close(&w), LA_SR_OK);
        rd_t r;
        const char *err = rd_archive(s.b, s.n, &r);
        CHECK(err == NULL);
        if (err == NULL && r.e[1].data != NULL) {
            char meta[700];
            const size_t m = r.e[1].usize < sizeof meta - 1u
                                 ? r.e[1].usize : sizeof meta - 1u;
            memcpy(meta, r.e[1].data, m);
            meta[m] = '\0';
            CHECK(strstr(meta, rates[i].text) != NULL);
            CHECK(strstr(meta, "probe2=GP14 J1.3\nunitsize=1\n") != NULL);
        }
        rd_free(&r);
        free(s.b);
    }
}

TEST_CASE(edges_expand_sample_by_sample_at_div_1_and_3)
{
    enum { N = 3000 };
    la_sr_edge_t *ed = malloc(N * sizeof *ed);
    REQUIRE_ALLOC(ed);
    uint64_t t = 7u;                 /* the first edge is t_start itself */
    for (size_t i = 0u; i < N; i++) {
        ed[i].t = t;
        ed[i].level = rnd8();
        t += 1u + (rnd8() % 300u);
    }
    const la_sr_edges_t e = { 12000000u, 7u, t, 0x5Au, ed, N };
    edges_round_trip(&e, 1u, 8u, "edges");
    edges_round_trip(&e, 3u, 8u, NULL);
    /* The last tick of the capture holds an edge. */
    ed[N - 1].t = t - 1u;
    edges_round_trip(&e, 1u, 8u, NULL);
    edges_round_trip(&e, 7u, 8u, NULL);
    free(ed);
}

TEST_CASE(an_empty_capture_has_one_empty_chunk)
{
    for (int k = 0; k < 3; k++) {
        sink_t s;
        sink_init(&s);
        zc_t zc;
        la_sr_comp_t comp;
        zc_init(&zc, &comp);
        la_sr_t w;
        const la_sr_info_t info = info_of(1000000u, 4u);
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, (k == 1) ? NULL : &comp),
                 LA_SR_OK);
        if (k == 2) {
            const la_sr_edges_t e = { 1000000u, 50u, 50u, 0x1u, NULL, 0u };
            CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_OK);
        }
        CHECK_EQ(la_sr_close(&w), LA_SR_OK);
        rd_t r;
        size_t n = 99u;
        uint8_t *got = rd_samples(&s, &r, &n);
        CHECK_EQ(r.n, 3u);
        CHECK_EQ(n, 0u);
        if (k == 0) {
            save(&s, "empty");
        }
        free(got);
        rd_free(&r);
        zc_free(&zc);
        free(s.b);
    }
    /* No edge in a span: level0 throughout. */
    const la_sr_edges_t e = { 1000000u, 0u, 300u, 0x3u, NULL, 0u };
    edges_round_trip(&e, 1u, 2u, NULL);
}

TEST_CASE(a_full_chunk_ends_without_an_empty_one_after_it)
{
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    const la_sr_info_t info = info_of(1000000u, 1u);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    const la_sr_edges_t e = { 1000000u, 0u, LA_SR_CHUNK_BYTES, 0x0u, NULL, 0u };
    CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_OK);
    CHECK_EQ(la_sr_close(&w), LA_SR_OK);
    rd_t r;
    CHECK(rd_archive(s.b, s.n, &r) == NULL);
    CHECK_EQ(r.n, 3u);
    CHECK_EQ(r.e[2].usize, LA_SR_CHUNK_BYTES);
    rd_free(&r);
    free(s.b);
}

TEST_CASE(the_cap_holds_64MiB_and_refuses_one_sample_more)
{
    la_sr_edge_t ed[6] = {
        { 0u, 0x01u }, { 1u, 0x00u }, { LA_SR_CHUNK_BYTES - 1u, 0x81u },
        { LA_SR_CHUNK_BYTES, 0x80u }, { LA_SR_CAP_BYTES / 2u, 0xFFu },
        { LA_SR_CAP_BYTES - 1u, 0x02u },
    };
    la_sr_edges_t e = { 12000000u, 0u, LA_SR_CAP_BYTES, 0x0u, ed, 6u };
    uint32_t div = 0u;
    CHECK_EQ(la_sr_edge_divisor(&e, LA_SR_CAP_BYTES, &div), LA_SR_OK);
    CHECK_EQ(div, 1u);
    {
        sink_t s;
        sink_init(&s);
        zc_t zc;
        la_sr_comp_t comp;
        zc_init(&zc, &comp);
        la_sr_t w;
        const la_sr_info_t info = info_of(12000000u, 8u);
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &comp), LA_SR_OK);
        CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_OK);
        const uint8_t one = 0u;
        CHECK_EQ(la_sr_samples(&w, &one, 1u), LA_SR_CAP);
        CHECK_EQ(la_sr_close(&w), LA_SR_CAP);
        free(s.b);
        zc_free(&zc);
    }
    /* At the cap exactly: 16 full chunks, every sample as the rule says. */
    edges_round_trip(&e, 1u, 8u, NULL);

    /* One tick more is refused before a sample is written. */
    e.t_end = LA_SR_CAP_BYTES + 1u;
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    const la_sr_info_t info = info_of(12000000u, 8u);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    const size_t before = s.n;
    CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_CAP);
    CHECK_EQ(s.n, before);
    CHECK_EQ(la_sr_samples(&w, (const uint8_t *)"x", 1u), LA_SR_CAP);
    free(s.b);

    /* Bytes and nibbles past the cap: the count is checked first. */
    for (int k = 0; k < 2; k++) {
        sink_init(&s);
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
        w.samples = LA_SR_CAP_BYTES - 1u;  /* as after 64MiB - 1 samples */
        const uint8_t two[2] = { 0u, 0u };
        CHECK_EQ((k == 0) ? la_sr_samples(&w, two, 2u)
                          : la_sr_nibbles(&w, two, 2u),
                 LA_SR_CAP);
        free(s.b);
    }

    /* Twice the cap at 12MHz takes every second tick: 6MHz. */
    const la_sr_edge_t ed2[3] = {
        { 0u, 0x01u }, { 2u, 0x00u }, { 2u * LA_SR_CAP_BYTES - 2u, 0x01u },
    };
    const la_sr_edges_t e2 = { 12000000u, 0u, 2u * LA_SR_CAP_BYTES, 0x0u, ed2,
                               3u };
    CHECK_EQ(la_sr_edge_divisor(&e2, LA_SR_CAP_BYTES, &div), LA_SR_OK);
    CHECK_EQ(div, 2u);
    CHECK_EQ(la_sr_edge_samples(&e2, div), LA_SR_CAP_BYTES);
}

/**
 * @brief The divisor of @p e for a cap of 1,000 samples with edge @p i
 *        moved to tick @p t; the edge is put back afterwards.
 */
static la_sr_err_t div_moved(la_sr_edge_t *ed, size_t i, uint64_t t,
                             const la_sr_edges_t *e)
{
    const uint64_t was = ed[i].t;
    ed[i].t = t;
    uint32_t div = 0u;
    const la_sr_err_t r = la_sr_edge_divisor(e, 1000u, &div);
    ed[i].t = was;
    return r;
}

TEST_CASE(the_divisor_divides_the_rate_and_keeps_edges_apart)
{
    la_sr_edge_t ed[4] = { { 0u, 1u }, { 4u, 0u }, { 8u, 1u }, { 2400u, 0u } };
    la_sr_edges_t e = { 1000000u, 0u, 2500u, 0u, ed, 4u };
    uint32_t div = 0u;
    /* 2,500 ticks into 1,000 samples needs 3; 1MHz / 3 is no whole rate. */
    CHECK_EQ(la_sr_edge_divisor(&e, 1000u, &div), LA_SR_OK);
    CHECK_EQ(div, 4u);
    CHECK_EQ(la_sr_edge_samples(&e, div), 625u);
    edges_round_trip(&e, div, 1u, "div4");
    /* Edges 4 ticks apart and 5 needed: refused. */
    CHECK_EQ(la_sr_edge_divisor(&e, 500u, &div), LA_SR_CAP);
    /* At 12MHz 3 divides: the smallest. */
    e.tick_hz = 12000000u;
    CHECK_EQ(la_sr_edge_divisor(&e, 1000u, &div), LA_SR_OK);
    CHECK_EQ(div, 3u);
    /* A capture that fits keeps every tick. */
    CHECK_EQ(la_sr_edge_divisor(&e, 2500u, &div), LA_SR_OK);
    CHECK_EQ(div, 1u);
    /* A prime tick rate below what is needed: refused. */
    la_sr_edges_t p = { 7u, 0u, 100u, 0u, NULL, 0u };
    CHECK_EQ(la_sr_edge_divisor(&p, 10u, &div), LA_SR_CAP);
    CHECK_EQ(la_sr_edge_divisor(&p, 15u, &div), LA_SR_OK);
    CHECK_EQ(div, 7u);
    p.t_end = 0u;
    CHECK_EQ(la_sr_edge_divisor(&p, 15u, &div), LA_SR_OK);
    CHECK_EQ(div, 1u);
    CHECK_EQ(la_sr_edge_samples(&p, 1u), 0u);
    /* Arguments and order. */
    CHECK_EQ(la_sr_edge_divisor(NULL, 10u, &div), LA_SR_ARG);
    CHECK_EQ(la_sr_edge_divisor(&e, 10u, NULL), LA_SR_ARG);
    CHECK_EQ(la_sr_edge_divisor(&e, 0u, &div), LA_SR_ARG);
    e.tick_hz = 0u;
    CHECK_EQ(la_sr_edge_divisor(&e, 10u, &div), LA_SR_ARG);
    e.tick_hz = 1000000u;
    CHECK_EQ(div_moved(ed, 2u, 4u, &e), LA_SR_ORDER);     /* one tick twice */
    CHECK_EQ(div_moved(ed, 2u, 3u, &e), LA_SR_ORDER);     /* falling stamps */
    CHECK_EQ(div_moved(ed, 3u, 2500u, &e), LA_SR_ORDER);  /* at t_end */
    CHECK_EQ(div_moved(ed, 3u, 2499u, &e), LA_SR_OK);     /* the last tick */
    e.t_start = 1u;                  /* the first edge before t_start */
    CHECK_EQ(la_sr_edge_divisor(&e, 1000u, &div), LA_SR_ORDER);
    e.t_start = 3000u;               /* t_end before t_start */
    CHECK_EQ(la_sr_edge_divisor(&e, 1000u, &div), LA_SR_ORDER);
    const la_sr_edges_t none = { 1000000u, 0u, 10u, 0u, NULL, 2u };
    CHECK_EQ(la_sr_edge_divisor(&none, 1000u, &div), LA_SR_ORDER);
    CHECK_EQ(la_sr_edge_samples(NULL, 1u), 0u);
    CHECK_EQ(la_sr_edge_samples(&e, 0u), 0u);
    const la_sr_edges_t ten = { 1000000u, 0u, 10u, 0u, NULL, 0u };
    CHECK_EQ(la_sr_edge_samples(&ten, 3u), 4u);
    CHECK_EQ(la_sr_edge_samples(&ten, 5u), 2u);

    /* Edges out of order are refused by the writer too, nothing written. */
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    const la_sr_info_t info = info_of(1000000u, 1u);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    const size_t before = s.n;
    CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_ORDER);
    CHECK_EQ(s.n, before);
    CHECK_EQ(la_sr_close(&w), LA_SR_ORDER);
    free(s.b);
}

/** @brief Write a small archive through a sink failing at @p fail_at. */
static la_sr_err_t write_small(size_t fail_at, bool deflated, size_t *len)
{
    sink_t s;
    sink_init(&s);
    s.fail_at = fail_at;
    zc_t zc;
    la_sr_comp_t comp;
    zc_init(&zc, &comp);
    la_sr_t w;
    const la_sr_info_t info = info_of(1000000u, 3u);
    la_sr_err_t r = la_sr_open(&w, &info, sink_put, &s,
                               deflated ? &comp : NULL);
    uint8_t data[300];
    for (size_t i = 0u; i < sizeof data; i++) {
        data[i] = (uint8_t)(i % 7u);
    }
    const la_sr_err_t r2 = la_sr_samples(&w, data, sizeof data);
    if (r == LA_SR_OK) {
        r = r2;
    } else if (r2 != r) {
        T_FAIL("the failure did not stay: %d then %d", r, r2);
    }
    const la_sr_err_t r3 = la_sr_close(&w);
    if (r == LA_SR_OK) {
        r = r3;
    } else if (r3 != r) {
        T_FAIL("the failure did not stay at close: %d then %d", r, r3);
    }
    if (r == LA_SR_OK) {
        rd_t rd;
        CHECK(rd_archive(s.b, s.n, &rd) == NULL);
        rd_free(&rd);
    }
    *len = s.n;
    zc_free(&zc);
    free(s.b);
    return r;
}

TEST_CASE(a_sink_failure_at_any_byte_fails_the_archive)
{
    for (int k = 0; k < 2; k++) {
        size_t len = 0u;
        CHECK_EQ(write_small(SIZE_MAX, k == 1, &len), LA_SR_OK);
        const size_t full = len;
        for (size_t at = 0u; at < full; at++) {
            const la_sr_err_t r = write_small(at, k == 1, &len);
            if (r != LA_SR_WRITE || len > at) {
                T_FAIL("fail at %zu (%s): %s, %zu bytes", at,
                       k ? "deflated" : "stored", la_sr_err_name(r), len);
                break;
            }
        }
    }
}

TEST_CASE(a_compressor_failure_fails_the_archive)
{
    for (int k = 0; k < 4; k++) {
        sink_t s;
        sink_init(&s);
        zc_t zc;
        la_sr_comp_t comp;
        zc_init(&zc, &comp);
        zc.fail_begin = (k == 0) ? 1 : (k == 3) ? 2 : 0;
        zc.fail_run = (k == 1) ? 1 : (k == 2) ? 2 : 0;
        la_sr_t w;
        const la_sr_info_t info = info_of(1000000u, 1u);
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &comp), LA_SR_OK);
        const uint8_t b[3] = { 1u, 0u, 1u };
        const la_sr_err_t r = la_sr_samples(&w, b, 3u);
        if (k == 3) {
            /* The second chunk's begin. */
            const la_sr_edges_t e = { 1000000u, 0u, LA_SR_CHUNK_BYTES, 0u,
                                      NULL, 0u };
            CHECK_EQ(r, LA_SR_OK);
            CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_COMPRESS);
        } else if (k == 2) {
            CHECK_EQ(r, LA_SR_OK);   /* the end of the stream fails */
        } else {
            CHECK_EQ(r, LA_SR_COMPRESS);
        }
        CHECK_EQ(la_sr_close(&w), LA_SR_COMPRESS);
        CHECK_EQ(la_sr_samples(&w, b, 3u), LA_SR_COMPRESS);
        zc_free(&zc);
        free(s.b);
    }
}

TEST_CASE(bad_arguments_are_refused)
{
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    la_sr_info_t info = info_of(1000000u, 8u);
    CHECK_EQ(la_sr_open(NULL, &info, sink_put, &s, NULL), LA_SR_ARG);
    CHECK_EQ(la_sr_open(&w, NULL, sink_put, &s, NULL), LA_SR_ARG);
    CHECK_EQ(la_sr_open(&w, &info, NULL, &s, NULL), LA_SR_ARG);
    la_sr_comp_t half = { zc_begin, NULL, NULL };
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &half), LA_SR_ARG);
    half.begin = NULL;
    half.run = zc_run;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, &half), LA_SR_ARG);
    info.samplerate_hz = 0u;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_ARG);
    info.samplerate_hz = 1u;
    info.probes = 0u;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_ARG);
    info.probes = 9u;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_ARG);
    info.probes = 1u;
    info.names = NULL;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_ARG);
    static const char *const bad[] = {
        NULL, "", " GP13", "GP13 ", "GP\\13", "GP\t13", "GP\x7F",
        "0123456789012345678901234567890X",
    };
    for (size_t i = 0u; i < sizeof bad / sizeof bad[0]; i++) {
        info.names = &bad[i];
        CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_ARG);
        CHECK_EQ(la_sr_samples(&w, (const uint8_t *)"a", 1u), LA_SR_ARG);
    }
    CHECK_EQ(s.n, 0u);
    static const char *const longest[] = { "0123456789012345678901234567890" };
    info.names = longest;
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    CHECK_EQ(la_sr_samples(&w, NULL, 0u), LA_SR_OK);
    CHECK_EQ(la_sr_samples(&w, NULL, 1u), LA_SR_ARG);
    CHECK_EQ(la_sr_close(&w), LA_SR_ARG);
    free(s.b);

    sink_init(&s);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    CHECK_EQ(la_sr_nibbles(&w, NULL, 1u), LA_SR_ARG);
    free(s.b);
    sink_init(&s);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    CHECK_EQ(la_sr_edges(&w, NULL, 1u), LA_SR_ARG);
    free(s.b);
    sink_init(&s);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    const la_sr_edges_t e = { 1000u, 0u, 10u, 0u, NULL, 0u };
    CHECK_EQ(la_sr_edges(&w, &e, 0u), LA_SR_ARG);
    free(s.b);

    sink_init(&s);
    CHECK_EQ(la_sr_open(&w, &info, sink_put, &s, NULL), LA_SR_OK);
    CHECK_EQ(la_sr_close(&w), LA_SR_OK);
    CHECK_EQ(la_sr_close(&w), LA_SR_CLOSED);
    CHECK_EQ(la_sr_samples(&w, (const uint8_t *)"a", 1u), LA_SR_CLOSED);
    CHECK_EQ(la_sr_nibbles(&w, (const uint8_t *)"a", 1u), LA_SR_CLOSED);
    CHECK_EQ(la_sr_edges(&w, &e, 1u), LA_SR_CLOSED);
    CHECK_EQ(la_sr_samples(NULL, (const uint8_t *)"a", 1u), LA_SR_ARG);
    CHECK_EQ(la_sr_close(NULL), LA_SR_ARG);
    free(s.b);

    CHECK_STR_EQ(la_sr_err_name(LA_SR_OK), "ok");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_ARG), "bad argument");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_ORDER), "edge order");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_CAP), "over 64MiB");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_WRITE), "write failed");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_COMPRESS), "compress failed");
    CHECK_STR_EQ(la_sr_err_name(LA_SR_CLOSED), "closed");
    CHECK_STR_EQ(la_sr_err_name((la_sr_err_t)99), "?");
}

int main(void)
{
    (void)setenv("TZ", "UTC0", 1);
    (void)mkdir(LA_SR_OUT_DIR, 0755);
    RUN(raw_bytes_cross_chunks_and_read_back_through_zlib);
    RUN(probe_1_alone_from_nibbles_stored);
    RUN(probe_8_carries_bit_7);
    RUN(the_rate_is_spelled_as_sigrok_spells_it);
    RUN(edges_expand_sample_by_sample_at_div_1_and_3);
    RUN(an_empty_capture_has_one_empty_chunk);
    RUN(a_full_chunk_ends_without_an_empty_one_after_it);
    RUN(the_cap_holds_64MiB_and_refuses_one_sample_more);
    RUN(the_divisor_divides_the_rate_and_keeps_edges_apart);
    RUN(a_sink_failure_at_any_byte_fails_the_archive);
    RUN(a_compressor_failure_fails_the_archive);
    RUN(bad_arguments_are_refused);
    return test_summary("la_sr");
}
