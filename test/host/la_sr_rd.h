/**
 * @file
 * @brief The sigrok session files of the logic analyser read back in the host
 *         suite: a sink in memory that fails on request, zlib as the compressor
 *         the panel's ROM deflate stands for, and a ZIP reader of the suite's
 *         own that inflates every entry and holds its CRC-32 and sizes to its
 *         central directory header and its data descriptor.
 *
 * test_la_sr, test_la_fmt_sr and test_la_fetch share it; greatest.h comes
 * first.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_SR_RD_H
#define RCBENCH_LA_SR_RD_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* next_in as a pointer to const: the input needs no cast. */
#define ZLIB_CONST
#include <zlib.h>

#include "la_sr.h"

/* ------------------------------------------------------------ the sink */

/** @brief Bytes in memory, failing once @c fail_at bytes are written. */
typedef struct {
    uint8_t *b;
    size_t   n;
    size_t   cap;
    size_t   fail_at;
} sink_t;

static inline int sink_put(void *ctx, const void *data, size_t n)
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

static inline void sink_init(sink_t *s)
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

static inline int zc_begin(void *ctx)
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

static inline int zc_run(void *ctx, const uint8_t *in, size_t n, bool last,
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

static inline void zc_init(zc_t *c, la_sr_comp_t *comp)
{
    memset(c, 0, sizeof *c);
    comp->begin = zc_begin;
    comp->run = zc_run;
    comp->ctx = c;
}

static inline void zc_free(zc_t *c)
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

static inline uint32_t get16(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8);
}
static inline uint32_t get32(const uint8_t *p)
{
    return get16(p) | (get16(p + 2) << 16);
}

static inline void rd_free(rd_t *r)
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
static inline const char *rd_data(rd_entry_t *e, const uint8_t *src,
                                  uint32_t csize, uint32_t usize,
                                  uint32_t crc)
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
static inline const char *rd_archive(const uint8_t *z, size_t len, rd_t *r)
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
static inline uint8_t *rd_samples(const sink_t *s, rd_t *r, size_t *n)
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
    uint8_t *all = calloc(total + 1u, 1u);
    REQUIRE_ALLOC(all);
    size_t at = 0u;
    for (unsigned i = 2u; i < r->n; i++) {
        memcpy(all + at, r->e[i].data, r->e[i].usize);
        at += r->e[i].usize;
    }
    *n = total;
    return all;
}

#endif /* RCBENCH_LA_SR_RD_H */
