/**
 * @file la_save.c
 * @brief A fetched logic analyser capture on the card. See la_save.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "la_save.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "fm_name.h"

/** @brief Room for a path with ".NEW" behind it. */
#define NEW_PATH (LA_SAVE_PATH + FM_NEW_SUFFIX_LEN)
/** @brief Room for the sidecar's text. */
#define SIDECAR_MAX 1024u

_Static_assert(sizeof(CARD_LA "/" LA_SAVE_PREFIX "999" LA_SAVE_TXT)
                   <= LA_SAVE_PATH,
               "a saved file's path fits LA_SAVE_PATH");

/** @brief A write through the chunk to one open file. */
typedef struct {
    const la_save_t *s;     /**< the save                     */
    void            *file;  /**< the open file                */
    size_t           used;  /**< bytes in the chunk           */
    uint64_t         total; /**< bytes handed in              */
    fm_err_t         err;   /**< the first failure            */
} sink_t;

/**
 * @brief Write out what the chunk holds.
 *
 * @param k The writer.
 * @return true when it went.
 */
static bool flush_chunk(sink_t *k)
{
    if (k->used != 0u && k->err == FM_OK) {
        k->err = k->s->io->write(k->s->io->ctx, k->file, k->s->chunk,
                                 k->used);
    }
    k->used = 0u;
    return k->err == FM_OK;
}

/**
 * @brief la_sr_put_fn: the bytes through the chunk.
 *
 * @param ctx The writer.
 * @param data The bytes.
 * @param n Their count.
 * @return 0, or -1 once a write failed.
 */
static int sink_put(void *ctx, const void *data, size_t n)
{
    sink_t *k = (sink_t *)ctx;
    const uint8_t *p = (const uint8_t *)data;
    while (n != 0u && k->err == FM_OK) {
        const size_t room = k->s->chunk_size - k->used;
        const size_t take = (n < room) ? n : room;
        memcpy(k->s->chunk + k->used, p, take);
        k->used += take;
        k->total += take;
        p += take;
        n -= take;
        if (k->used == k->s->chunk_size) {
            (void)flush_chunk(k);
        }
    }
    return (k->err == FM_OK) ? 0 : -1;
}

/** @brief card_make_dirs()'s context: the card and its last answer. */
typedef struct {
    const fm_io_t *io;  /**< the card                         */
    fm_err_t       err; /**< what the failing level answered  */
} mk_t;

/**
 * @brief card_make_dirs()'s make through the card's table.
 *
 * @param ctx The mk_t.
 * @param level The folder.
 * @return CARD_DIR_OK when it is there.
 */
static card_dir_t mk_level(void *ctx, const char *level)
{
    mk_t *m = (mk_t *)ctx;
    const fm_err_t e = m->io->mkdir(m->io->ctx, level);
    fm_stat_t st;
    if (e == FM_OK) {
        return CARD_DIR_OK;
    }
    if (e == FM_ERR_EXISTS && m->io->stat(m->io->ctx, level, &st) == FM_OK
        && st.is_dir) {
        return CARD_DIR_OK;
    }
    m->err = (e == FM_ERR_EXISTS) ? FM_ERR_NAME : e;
    return CARD_DIR_FAILED;
}

/**
 * @brief The number of LA<digits> with extension @p ext of @p name, or 0.
 *
 * @param name The entry's name.
 * @param ext LA_SAVE_SR or LA_SAVE_TXT.
 * @return The number, capped at LA_SAVE_NUMBER_MAX + 1; 0 for another name.
 */
static unsigned number_of(const char *name, const char *ext)
{
    const size_t pre = sizeof(LA_SAVE_PREFIX) - 1u;
    const size_t el = strlen(ext);
    const size_t len = strlen(name);
    if (len <= pre + el) {
        return 0u;
    }
    for (size_t i = 0u; i < pre; i++) {
        if (toupper((unsigned char)name[i]) != LA_SAVE_PREFIX[i]) {
            return 0u;
        }
    }
    for (size_t i = 0u; i < el; i++) {
        if (toupper((unsigned char)name[len - el + i]) != ext[i]) {
            return 0u;
        }
    }
    unsigned v = 0u;
    for (size_t i = pre; i < len - el; i++) {
        const unsigned char c = (unsigned char)name[i];
        if (!isdigit(c)) {
            return 0u;
        }
        if (v <= LA_SAVE_NUMBER_MAX) {
            v = v * 10u + (unsigned)(c - '0');
        }
    }
    return (v > LA_SAVE_NUMBER_MAX) ? LA_SAVE_NUMBER_MAX + 1u : v;
}

/**
 * @brief A walk's visit: the highest number of a capture or sidecar.
 *
 * @param entry The entry.
 * @param vctx The highest so far, an unsigned.
 */
static void next_visit(const fm_dirent_t *entry, void *vctx)
{
    unsigned *high = (unsigned *)vctx;
    if (entry->is_dir) {
        return;
    }
    unsigned v = number_of(entry->name, LA_SAVE_SR);
    const unsigned t = number_of(entry->name, LA_SAVE_TXT);
    v = (t > v) ? t : v;
    if (v > *high) {
        *high = v;
    }
}

/**
 * @brief The next number, on a card already held.
 *
 * @param io The card.
 * @param number Receives the number.
 * @return FM_OK, or the walk's failure.
 */
static fm_err_t next_held(const fm_io_t *io, unsigned *number)
{
    unsigned high = 0u;
    fm_err_t e = io->walk(io->ctx, CARD_LA, next_visit, &high, NULL);
    if (e == FM_ERR_NOT_FOUND) {
        e = FM_OK;
    }
    *number = (high > LA_SAVE_NUMBER_MAX) ? LA_SAVE_NUMBER_MAX + 1u
                                          : high + 1u;
    return e;
}

fm_err_t la_save_next(const fm_io_t *io, unsigned *number)
{
    if (io == NULL || number == NULL) {
        return FM_ERR_ARG;
    }
    *number = 1u;
    if (!io->mounted(io->ctx)) {
        return FM_ERR_NO_CARD;
    }
    if (!io->hold(io->ctx, io->mounts(io->ctx))) {
        return FM_ERR_CARD_GONE;
    }
    const fm_err_t e = next_held(io, number);
    io->release(io->ctx);
    return e;
}

/**
 * @brief The archive into an open file.
 *
 * @param s The save.
 * @param k The writer, its file open.
 * @param out Takes the archive's failure and what the file holds.
 * @return FM_OK, or why not.
 */
static fm_err_t write_sr(const la_save_t *s, sink_t *k, la_save_out_t *out)
{
    out->sr_err = la_sr_cap_write(s->w, &s->cap, s->scratch, s->scratch_n,
                                  s->mtime, sink_put, k, s->comp, &out->info);
    if (k->err != FM_OK) {
        return k->err;
    }
    if (out->sr_err == LA_SR_CAP) {
        return FM_ERR_TOO_BIG;
    }
    return (out->sr_err == LA_SR_OK) ? FM_OK : FM_ERR_IO;
}

/**
 * @brief The sidecar's text.
 *
 * @param s The save.
 * @param out What the archive came to.
 * @param name The capture's file name.
 * @param buf Takes the text.
 * @param n Room in @p buf.
 * @return Bytes of the text, at most @p n - 1.
 */
static size_t sidecar(const la_save_t *s, const la_save_out_t *out,
                      const char *name, char *buf, size_t n)
{
    const la_sr_cap_info_t *in = &out->info;
    const bool raw = s->cap.fmt == LA_SR_FMT_RAW4
                     || s->cap.fmt == LA_SR_FMT_RAW8;
    char pins[LA_SR_PROBES_MAX * LA_SR_CAP_NAME];
    size_t p = 0u;
    pins[0] = '\0';
    for (unsigned i = 0u; i < in->probes; i++) {
        p += (size_t)snprintf(pins + p, sizeof pins - p, "%s%s",
                              (i == 0u) ? "" : ",", in->name[i]);
    }
    char trig[24];
    if (s->trig == LA_SAVE_NO_TRIG) {
        (void)snprintf(trig, sizeof trig, "none");
    } else {
        (void)snprintf(trig, sizeof trig, "%s %" PRIu32,
                       raw ? "sample" : "event", s->trig);
    }
    int w = snprintf(
        buf, n,
        "file: %s\nboard: %s\niomcu: %s\nlayout: %s\npins: %s\n"
        "%s: %" PRIu32 "Hz\n%s: %" PRIu32 "\ntrigger: %s\nend: %s\n"
        "overflow: %s\ncapture: %" PRIu32 " bytes, CRC-32 0x%08" PRIX32
        ", checked\nfile rate: %" PRIu64 "Hz, divisor %" PRIu32
        ", samples %" PRIu64 "\n",
        name, (s->board != NULL) ? s->board : "?",
        (s->iomcu != NULL) ? s->iomcu : "?", la_sr_fmt_name(s->cap.fmt),
        pins, raw ? "sample rate" : "stamp clock", s->cap.rate_hz,
        raw ? "samples" : "events", s->cap.count, trig,
        (s->end != NULL) ? s->end : "?", s->overflow ? "yes" : "no",
        s->cap.bytes, s->crc, in->samplerate_hz, in->div, in->samples);
    size_t at = (w < 0) ? 0u : (((size_t)w < n) ? (size_t)w : n - 1u);
    if (!raw && at < n) {
        w = snprintf(buf + at, n - at,
                     "changes: %" PRIu32 " kept, %" PRIu32
                     " of unselected pins dropped, %" PRIu32
                     " on a shared stamp\n",
                     in->edges, in->dropped, in->merged);
        at += (w < 0) ? 0u : (((size_t)w < n - at) ? (size_t)w : n - at - 1u);
    }
    if (at < n) {
        w = snprintf(buf + at, n - at,
                     "fetch: %" PRIu32 " blocks, %" PRIu32
                     " asked again, %" PRIu32 " links lost\n",
                     s->blocks, s->refetched, s->links_lost);
        at += (w < 0) ? 0u : (((size_t)w < n - at) ? (size_t)w : n - at - 1u);
    }
    return at;
}

/**
 * @brief One file: "<path>.NEW" written by the capture or the sidecar,
 *        then renamed to @p path; no file of either name on a failure.
 *
 * @param s The save.
 * @param path The file's path.
 * @param text The sidecar's text, or NULL for the capture.
 * @param len Bytes of @p text.
 * @param out Takes the archive's results and the bytes written.
 * @return FM_OK, or why not.
 */
static fm_err_t write_file(const la_save_t *s, const char *path,
                           const char *text, size_t len, la_save_out_t *out)
{
    const fm_io_t *io = s->io;
    char temp[NEW_PATH];
    (void)snprintf(temp, sizeof temp, "%s%s", path, FM_NEW_SUFFIX);
    /* A ".NEW" a power cut left. */
    (void)io->unlink(io->ctx, temp);
    sink_t k = { .s = s, .file = NULL, .used = 0u, .total = 0u,
                 .err = FM_OK };
    fm_err_t e = io->open(io->ctx, temp, FM_OPEN_NEW, &k.file);
    if (e != FM_OK) {
        return e;
    }
    if (text == NULL) {
        e = write_sr(s, &k, out);
    } else {
        e = (sink_put(&k, text, len) == 0) ? FM_OK : k.err;
    }
    if (e == FM_OK && !flush_chunk(&k)) {
        e = k.err;
    }
    if (e == FM_OK) {
        e = io->sync(io->ctx, k.file);
    }
    const fm_err_t closed = io->close(io->ctx, k.file);
    if (e == FM_OK) {
        e = closed;
    }
    if (e == FM_OK) {
        e = io->rename(io->ctx, temp, path);
    }
    if (e != FM_OK) {
        (void)io->unlink(io->ctx, temp);
    } else if (text == NULL) {
        out->bytes = k.total;
    }
    return e;
}

/**
 * @brief Whether a save names everything it writes with.
 *
 * @param s The save.
 * @return true when it may run.
 */
static bool save_ok(const la_save_t *s)
{
    return s != NULL && s->io != NULL && s->chunk != NULL
           && s->chunk_size >= 64u && s->w != NULL;
}

fm_err_t la_save_run(const la_save_t *s, la_save_out_t *out)
{
    la_save_out_t own;
    la_save_out_t *o = (out != NULL) ? out : &own;
    memset(o, 0, sizeof *o);
    if (!save_ok(s)) {
        return FM_ERR_ARG;
    }
    const fm_io_t *io = s->io;
    if (!io->mounted(io->ctx)) {
        return FM_ERR_NO_CARD;
    }
    if (!io->hold(io->ctx, io->mounts(io->ctx))) {
        return FM_ERR_CARD_GONE;
    }
    mk_t made = { .io = io, .err = FM_ERR_IO };
    fm_err_t e = FM_OK;
    if (card_make_dirs(CARD_LA, mk_level, &made) != CARD_DIR_OK) {
        e = made.err;
    }
    if (e == FM_OK) {
        e = next_held(io, &o->number);
    }
    if (e == FM_OK && o->number > LA_SAVE_NUMBER_MAX) {
        e = FM_ERR_FULL;
    }
    if (e == FM_OK) {
        (void)snprintf(o->sr, sizeof o->sr, "%s/%s%03u%s", CARD_LA,
                       LA_SAVE_PREFIX, o->number, LA_SAVE_SR);
        (void)snprintf(o->txt, sizeof o->txt, "%s/%s%03u%s", CARD_LA,
                       LA_SAVE_PREFIX, o->number, LA_SAVE_TXT);
        e = write_file(s, o->sr, NULL, 0u, o);
    }
    if (e == FM_OK) {
        char text[SIDECAR_MAX];
        const size_t len = sidecar(s, o, o->sr + sizeof(CARD_LA), text,
                                   sizeof text);
        e = write_file(s, o->txt, text, len, o);
        if (e != FM_OK) {
            (void)io->unlink(io->ctx, o->sr);
        }
    }
    io->release(io->ctx);
    return e;
}
