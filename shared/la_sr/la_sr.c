/**
 * @file
 * @brief A logic analyser capture as a sigrok `.sr` file. See la_sr.h.
 *
 * The metadata follows libsigrok's srzip output (src/output/srzip.c):
 * the keys in its order, the rate as sr_samplerate_string() spells it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "la_sr.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "base_crc32.h"
#include "wa_zip.h"

/** @brief Bytes of the fill buffer that nibbles and edge runs expand into. */
#define FILL_BYTES 512u
/** @brief Bytes the metadata text takes at most: 8 probes of 31-byte names fit. */
#define META_MAX 640u
/** @brief Bytes of the largest local header or descriptor la_sr writes. */
#define PIECE_MAX 64u

/* An archive at the cap stays far from ZIP64 even when nothing deflates. */
_Static_assert(LA_SR_CAP_BYTES + LA_SR_CAP_BYTES / 64u < WA_ZIP_MAX32 / 2u,
               "the cap keeps the archive below 4GiB");
_Static_assert(LA_SR_CHUNK_BYTES <= UINT32_MAX, "a chunk's size is 32-bit");

/* ------------------------------------------------------------ output */

/**
 * @brief The sink as the archive sees it: count the bytes, keep a failure.
 *
 * @param ctx The archive.
 * @param data The bytes.
 * @param n The count.
 * @return 0, or -1 when the sink failed.
 */
static int out(void *ctx, const void *data, size_t n)
{
    la_sr_t *w = (la_sr_t *)ctx;
    if (n == 0u) {
        return 0;
    }
    if (w->put(w->put_ctx, data, n) != 0) {
        if (w->err == LA_SR_OK) {
            w->err = LA_SR_WRITE;
        }
        return -1;
    }
    w->at += n;
    return 0;
}

/**
 * @brief Start an entry: its record and its local header.
 *
 * @param w The archive.
 * @param name The entry's name, at most 12 bytes.
 * @param method WA_ZIP_STORED or WA_ZIP_DEFLATED.
 * @return LA_SR_OK or LA_SR_WRITE.
 */
static la_sr_err_t entry_begin(la_sr_t *w, const char *name, uint16_t method)
{
    la_sr_entry_t *e = &w->entry[w->entries];
    memset(e, 0, sizeof *e);
    e->name_len = (uint8_t)strlen(name);
    memcpy(e->name, name, e->name_len);
    e->offset = w->at;
    e->method = method;
    w->entries++;
    uint8_t piece[PIECE_MAX];
    const size_t k = wa_zip_local_method(piece, e->name, e->name_len,
                                         LA_SR_CHUNK_BYTES, w->mtime, method);
    return (out(w, piece, k) == 0) ? LA_SR_OK : LA_SR_WRITE;
}

/**
 * @brief End the last entry: its data descriptor.
 *
 * @param w The archive.
 * @param data_at Where its bytes started.
 * @return LA_SR_OK or LA_SR_WRITE.
 */
static la_sr_err_t entry_end(la_sr_t *w, uint64_t data_at)
{
    la_sr_entry_t *e = &w->entry[w->entries - 1u];
    e->csize = (uint32_t)(w->at - data_at);
    uint8_t piece[PIECE_MAX];
    const size_t k = wa_zip_desc_sizes(piece, e->crc, e->csize, e->usize);
    return (out(w, piece, k) == 0) ? LA_SR_OK : LA_SR_WRITE;
}

/**
 * @brief Write a whole stored entry.
 *
 * @param w The archive.
 * @param name Its name.
 * @param data Its bytes.
 * @param n Their count.
 * @return LA_SR_OK or LA_SR_WRITE.
 */
static la_sr_err_t entry_whole(la_sr_t *w, const char *name, const char *data,
                               size_t n)
{
    if (entry_begin(w, name, WA_ZIP_STORED) != LA_SR_OK) {
        return LA_SR_WRITE;
    }
    const uint64_t data_at = w->at;
    la_sr_entry_t *e = &w->entry[w->entries - 1u];
    e->crc = base_crc32_fast(0u, data, n);
    e->usize = (uint32_t)n;
    if (out(w, data, n) != 0) {
        return LA_SR_WRITE;
    }
    return entry_end(w, data_at);
}

/* ------------------------------------------------------------ chunks */

/**
 * @brief Where the open chunk's bytes started.
 * @param w the archive, a chunk open
 * @return the offset in the archive, bytes
 */
static uint64_t chunk_data_at(const la_sr_t *w)
{
    const la_sr_entry_t *e = &w->entry[w->entries - 1u];
    return e->offset + wa_zip_local_bytes(e->name_len, LA_SR_CHUNK_BYTES);
}

/**
 * @brief Begin the next `logic-1-N` chunk.
 *
 * @param w The archive.
 * @return LA_SR_OK, LA_SR_WRITE or LA_SR_COMPRESS.
 */
static la_sr_err_t chunk_begin(la_sr_t *w)
{
    char name[16];
    (void)snprintf(name, sizeof name, "logic-1-%u", w->entries - 1u);
    const uint16_t method = (w->comp != NULL) ? WA_ZIP_DEFLATED
                                              : WA_ZIP_STORED;
    if (entry_begin(w, name, method) != LA_SR_OK) {
        return LA_SR_WRITE;
    }
    w->in_chunk = true;
    if (w->comp != NULL && w->comp->begin(w->comp->ctx) != 0) {
        return LA_SR_COMPRESS;
    }
    return LA_SR_OK;
}

/**
 * @brief Hand bytes to the open chunk's stream.
 *
 * @param w The archive.
 * @param s The bytes; NULL when @p n is 0.
 * @param n The count.
 * @param last The chunk ends after them.
 * @return LA_SR_OK, LA_SR_WRITE or LA_SR_COMPRESS.
 */
static la_sr_err_t chunk_run(la_sr_t *w, const uint8_t *s, size_t n,
                             bool last)
{
    if (w->comp == NULL) {
        return (out(w, s, n) == 0) ? LA_SR_OK : LA_SR_WRITE;
    }
    if (w->comp->run(w->comp->ctx, s, n, last, out, w) != 0) {
        return (w->err != LA_SR_OK) ? w->err : LA_SR_COMPRESS;
    }
    return (w->err != LA_SR_OK) ? w->err : LA_SR_OK;
}

/**
 * @brief End the open chunk: the end of its stream and its descriptor.
 *
 * @param w The archive.
 * @return LA_SR_OK, LA_SR_WRITE or LA_SR_COMPRESS.
 */
static la_sr_err_t chunk_end(la_sr_t *w)
{
    const la_sr_err_t r = chunk_run(w, NULL, 0u, true);
    if (r != LA_SR_OK) {
        return r;
    }
    w->in_chunk = false;
    return entry_end(w, chunk_data_at(w));
}

/**
 * @brief Keep @p r as the archive's failure when it is the first.
 *
 * @param w The archive.
 * @param r The result.
 * @return The archive's failure, LA_SR_OK when there is none.
 */
static la_sr_err_t keep(la_sr_t *w, la_sr_err_t r)
{
    if (w->err == LA_SR_OK) {
        w->err = r;
    }
    return w->err;
}

/**
 * @brief Whether the archive takes another write.
 *
 * @param w The archive.
 * @return LA_SR_OK, LA_SR_ARG for NULL, LA_SR_CLOSED, or the earlier failure.
 */
static la_sr_err_t can_write(const la_sr_t *w)
{
    if (w == NULL) {
        return LA_SR_ARG;
    }
    if (w->err != LA_SR_OK) {
        return w->err;
    }
    return w->closed ? LA_SR_CLOSED : LA_SR_OK;
}

/**
 * @brief Add samples whose count is already checked against the cap.
 *
 * @param w The archive.
 * @param s The samples.
 * @param n The count.
 * @return LA_SR_OK or the failure.
 */
static la_sr_err_t feed(la_sr_t *w, const uint8_t *s, size_t n)
{
    while (n > 0u) {
        if (!w->in_chunk && keep(w, chunk_begin(w)) != LA_SR_OK) {
            return w->err;
        }
        la_sr_entry_t *e = &w->entry[w->entries - 1u];
        const size_t room = (size_t)(LA_SR_CHUNK_BYTES - e->usize);
        const size_t m = (n < room) ? n : room;
        e->crc = base_crc32_fast(e->crc, s, m);
        e->usize += (uint32_t)m;
        w->samples += m;
        if (keep(w, chunk_run(w, s, m, false)) != LA_SR_OK) {
            return w->err;
        }
        if (e->usize == LA_SR_CHUNK_BYTES
            && keep(w, chunk_end(w)) != LA_SR_OK) {
            return w->err;
        }
        s += m;
        n -= m;
    }
    return LA_SR_OK;
}

/**
 * @brief Add @p n copies of @p level.
 *
 * @param w The archive.
 * @param level The sample.
 * @param n The count, already checked against the cap.
 * @return LA_SR_OK or the failure.
 */
static la_sr_err_t fill(la_sr_t *w, uint8_t level, uint64_t n)
{
    uint8_t buf[FILL_BYTES];
    memset(buf, level, sizeof buf);
    while (n > 0u) {
        const size_t m = (n < FILL_BYTES) ? (size_t)n : FILL_BYTES;
        if (feed(w, buf, m) != LA_SR_OK) {
            return w->err;
        }
        n -= m;
    }
    return LA_SR_OK;
}

/* ------------------------------------------------------------ metadata */

/**
 * @brief Whether @p name is a probe name the metadata can carry: 1 to
 *        LA_SR_NAME_MAX printable ASCII bytes, no backslash (GKeyFile's
 *        escape), no leading or trailing space (GKeyFile trims them).
 *
 * @param name The name.
 * @return true when @p name is a probe name the metadata can carry.
 */
static bool name_ok(const char *name)
{
    if (name == NULL) {
        return false;
    }
    const size_t n = strlen(name);
    if (n == 0u || n > LA_SR_NAME_MAX || name[0] == ' '
        || name[n - 1u] == ' ') {
        return false;
    }
    for (size_t i = 0u; i < n; i++) {
        const unsigned char c = (unsigned char)name[i];
        if (c < 0x20u || c > 0x7Eu || c == '\\') {
            return false;
        }
    }
    return true;
}

/**
 * @brief The rate as libsigrok's sr_samplerate_string() spells it:
 *        "12 MHz", "500 kHz", "2289 Hz".
 *
 * @param buf Receives the text.
 * @param cap Bytes @p buf holds.
 * @param hz The rate.
 */
static void rate_text(char *buf, size_t cap, uint64_t hz)
{
    static const struct {
        uint64_t    div;
        const char *unit;
    } units[] = {
        { 1000000000u, "GHz" }, { 1000000u, "MHz" }, { 1000u, "kHz" },
    };
    for (size_t i = 0u; i < sizeof units / sizeof units[0]; i++) {
        if (hz % units[i].div == 0u) {
            (void)snprintf(buf, cap, "%" PRIu64 " %s", hz / units[i].div,
                           units[i].unit);
            return;
        }
    }
    (void)snprintf(buf, cap, "%" PRIu64 " Hz", hz);
}

/**
 * @brief The metadata text.
 *
 * @param info What it says, checked.
 * @param buf Receives it; META_MAX bytes.
 * @return Its length, in bytes.
 */
static size_t meta_text(const la_sr_info_t *info, char *buf)
{
    char rate[32];
    rate_text(rate, sizeof rate, info->samplerate_hz);
    int k = snprintf(buf, META_MAX,
                     "[global]\nsigrok version=%s\n\n[device 1]\n"
                     "capturefile=logic-1\ntotal probes=%u\nsamplerate=%s\n"
                     "total analog=0\n",
                     LA_SR_SIGROK_VERSION, info->probes, rate);
    size_t len = (size_t)k;
    for (unsigned i = 0u; i < info->probes; i++) {
        k = snprintf(buf + len, META_MAX - len, "probe%u=%s\n", i + 1u,
                     info->names[i]);
        len += (size_t)k;
    }
    k = snprintf(buf + len, META_MAX - len, "unitsize=1\n");
    return len + (size_t)k;
}

/* ------------------------------------------------------------ the API */

la_sr_err_t la_sr_open(la_sr_t *w, const la_sr_info_t *info, la_sr_put_fn put,
                       void *put_ctx, const la_sr_comp_t *comp)
{
    if (w == NULL) {
        return LA_SR_ARG;
    }
    memset(w, 0, sizeof *w);
    w->put = put;
    w->put_ctx = put_ctx;
    w->comp = comp;
    if (put == NULL || info == NULL || info->samplerate_hz == 0u
        || info->probes == 0u || info->probes > LA_SR_PROBES_MAX
        || info->names == NULL
        || (comp != NULL && (comp->begin == NULL || comp->run == NULL))) {
        return keep(w, LA_SR_ARG);
    }
    for (unsigned i = 0u; i < info->probes; i++) {
        if (!name_ok(info->names[i])) {
            return keep(w, LA_SR_ARG);
        }
    }
    w->mtime = info->mtime;
    char meta[META_MAX];
    const size_t n = meta_text(info, meta);
    if (keep(w, entry_whole(w, "version", "2", 1u)) != LA_SR_OK) {
        return w->err;
    }
    return keep(w, entry_whole(w, "metadata", meta, n));
}

la_sr_err_t la_sr_samples(la_sr_t *w, const uint8_t *s, size_t n)
{
    const la_sr_err_t r = can_write(w);
    if (r != LA_SR_OK) {
        return r;
    }
    if (n == 0u) {
        return LA_SR_OK;
    }
    if (s == NULL) {
        return keep(w, LA_SR_ARG);
    }
    if (n > LA_SR_CAP_BYTES - w->samples) {
        return keep(w, LA_SR_CAP);
    }
    return feed(w, s, n);
}

la_sr_err_t la_sr_nibbles(la_sr_t *w, const uint8_t *p, size_t n)
{
    const la_sr_err_t r = can_write(w);
    if (r != LA_SR_OK) {
        return r;
    }
    if (n == 0u) {
        return LA_SR_OK;
    }
    if (p == NULL) {
        return keep(w, LA_SR_ARG);
    }
    if (n > LA_SR_CAP_BYTES - w->samples) {
        return keep(w, LA_SR_CAP);
    }
    uint8_t buf[FILL_BYTES] = { 0 };
    size_t done = 0u;
    while (done < n) {
        const size_t m = (n - done < FILL_BYTES) ? n - done : FILL_BYTES;
        for (size_t i = 0u; i < m; i++) {
            const size_t j = done + i;
            const uint8_t b = p[j / 2u];
            buf[i] = (uint8_t)(((j % 2u) == 0u) ? (b & 0x0Fu) : (b >> 4));
        }
        if (feed(w, buf, m) != LA_SR_OK) {
            return w->err;
        }
        done += m;
    }
    return LA_SR_OK;
}

la_sr_err_t la_sr_close(la_sr_t *w)
{
    const la_sr_err_t r = can_write(w);
    if (r != LA_SR_OK) {
        return r;
    }
    w->closed = true;
    if (w->entries == 2u && keep(w, chunk_begin(w)) != LA_SR_OK) {
        return w->err;
    }
    if (w->in_chunk && keep(w, chunk_end(w)) != LA_SR_OK) {
        return w->err;
    }
    const uint64_t cd_offset = w->at;
    uint8_t piece[WA_ZIP_PIECE_MAX];
    for (unsigned i = 0u; i < w->entries; i++) {
        const la_sr_entry_t *e = &w->entry[i];
        const size_t k = wa_zip_central_method(piece, e->name, e->name_len,
                                               e->csize, e->usize, e->crc,
                                               e->offset, w->mtime, e->method);
        if (out(w, piece, k) != 0) {
            return w->err;
        }
    }
    const size_t k = wa_zip_end(piece, w->entries, w->at - cd_offset,
                                cd_offset);
    (void)out(w, piece, k);
    return w->err;
}

const char *la_sr_err_name(la_sr_err_t e)
{
    switch (e) {
    case LA_SR_OK:       return "ok";
    case LA_SR_ARG:      return "bad argument";
    case LA_SR_ORDER:    return "edge order";
    case LA_SR_CAP:      return "over 64MiB";
    case LA_SR_WRITE:    return "write failed";
    case LA_SR_COMPRESS: return "compress failed";
    case LA_SR_CLOSED:   return "closed";
    }
    return "?";
}

/* ------------------------------------------------------------ edges */

/**
 * @brief Whether the edges rise strictly and lie inside the capture.
 *
 * @param e The capture.
 * @return true when they do.
 */
static bool edges_ok(const la_sr_edges_t *e)
{
    if (e->t_end < e->t_start || (e->n > 0u && e->edge == NULL)) {
        return false;
    }
    for (size_t i = 0u; i < e->n; i++) {
        const uint64_t t = e->edge[i].t;
        if (t < e->t_start || t >= e->t_end
            || (i > 0u && t <= e->edge[i - 1u].t)) {
            return false;
        }
    }
    return true;
}

uint64_t la_sr_edge_samples(const la_sr_edges_t *e, uint32_t div)
{
    if (e == NULL || div == 0u || e->t_end <= e->t_start) {
        return 0u;
    }
    const uint64_t span = e->t_end - e->t_start;
    return span / div + ((span % div != 0u) ? 1u : 0u);
}

la_sr_err_t la_sr_edge_divisor(const la_sr_edges_t *e, uint64_t cap,
                               uint32_t *div)
{
    if (e == NULL || div == NULL || e->tick_hz == 0u || cap == 0u) {
        return LA_SR_ARG;
    }
    if (!edges_ok(e)) {
        return LA_SR_ORDER;
    }
    uint64_t gap = UINT64_MAX;
    for (size_t i = 1u; i < e->n; i++) {
        const uint64_t g = e->edge[i].t - e->edge[i - 1u].t;
        gap = (g < gap) ? g : gap;
    }
    const uint64_t span = (e->t_end > e->t_start) ? e->t_end - e->t_start : 0u;
    uint64_t d = span / cap + ((span % cap != 0u) ? 1u : 0u);
    d = (d == 0u) ? 1u : d;
    uint64_t top = (gap < e->tick_hz) ? gap : e->tick_hz;
    top = (top < UINT32_MAX) ? top : UINT32_MAX;
    for (; d <= top; d++) {
        if (e->tick_hz % d == 0u) {
            *div = (uint32_t)d;
            return LA_SR_OK;
        }
    }
    return LA_SR_CAP;
}

la_sr_err_t la_sr_edges(la_sr_t *w, const la_sr_edges_t *e, uint32_t div)
{
    const la_sr_err_t r = can_write(w);
    if (r != LA_SR_OK) {
        return r;
    }
    if (e == NULL || div == 0u) {
        return keep(w, LA_SR_ARG);
    }
    if (!edges_ok(e)) {
        return keep(w, LA_SR_ORDER);
    }
    const uint64_t total = la_sr_edge_samples(e, div);
    if (total > LA_SR_CAP_BYTES - w->samples) {
        return keep(w, LA_SR_CAP);
    }
    uint64_t i = 0u;
    uint8_t level = e->level0;
    for (size_t k = 0u; k < e->n; k++) {
        const uint64_t s = (e->edge[k].t - e->t_start) / div;
        if (s > i) {
            if (fill(w, level, s - i) != LA_SR_OK) {
                return w->err;
            }
            i = s;
        }
        level = e->edge[k].level;
    }
    return fill(w, level, total - i);
}
