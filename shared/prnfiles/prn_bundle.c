/**
 * @file prn_bundle.c
 * @brief The printer files' bundle of a release, read strictly
 *        (prn_bundle.h).
 *
 * One pass over the bytes, no heap, no recursion.  Each line of the
 * bundle's own is at most PRNB_LINE_MAX bytes before its LF; a file's
 * block is taken by the count its `file` line gives, so a file's own lines
 * are never read as the bundle's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_bundle.h"

#include <stdio.h>
#include <string.h>

/** @brief The header's text before the release's number, of form
 *         PRNB_FORMAT. */
#define HEAD_TEXT "rcbench printers, bundle 1, release v"
_Static_assert(PRNB_FORMAT == 1u, "the header's text names form 1");

/** @brief The reader's place in the bundle. */
typedef struct {
    const uint8_t *b;    /**< the bundle */
    size_t         n;    /**< its bytes */
    size_t         pos;  /**< the next byte */
    uint32_t       line; /**< the bundle's line of the last line taken */
} rd_t;

/**
 * @brief Take the next line of the bundle's own.
 * @param r   the reader
 * @param out takes its first byte
 * @param len takes its bytes before the LF
 * @return false at the end, for a line over PRNB_LINE_MAX bytes, a line
 *         without an LF, or a byte outside 0x20 to 0x7E
 */
static bool next_line(rd_t *r, const char **out, size_t *len)
{
    if (r->pos >= r->n) {
        return false;
    }
    const uint8_t *p = r->b + r->pos;
    const size_t left = r->n - r->pos;
    size_t k = 0u;
    while (k < left && p[k] != '\n') {
        if (k >= PRNB_LINE_MAX || p[k] < 0x20u || p[k] > 0x7Eu) {
            return false;
        }
        ++k;
    }
    if (k == left) {
        return false;
    }
    *out = (const char *)p;
    *len = k;
    r->pos += k + 1u;
    r->line += 1u;
    return true;
}

/**
 * @brief Whether a line is exactly @p want.
 * @param l    the line
 * @param n    its bytes
 * @param want the text
 * @return true when equal
 */
static bool line_is(const char *l, size_t n, const char *want)
{
    return n == strlen(want) && memcmp(l, want, n) == 0;
}

/**
 * @brief A decimal number of 1 to @p digits digits, no leading zero.
 * @param t      the text
 * @param n      its bytes
 * @param digits the most digits
 * @param out    takes the value
 * @return false for anything else
 */
static bool number(const char *t, size_t n, size_t digits, uint32_t *out)
{
    if (n == 0u || n > digits || (n > 1u && t[0] == '0')) {
        return false;
    }
    uint32_t v = 0u;
    for (size_t i = 0; i < n; ++i) {
        if (t[i] < '0' || t[i] > '9') {
            return false;
        }
        v = v * 10u + (uint32_t)(t[i] - '0');
    }
    *out = v;
    return true;
}

/**
 * @brief One hex digit, lower case.
 * @param c the character
 * @return its value, or -1
 */
static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

/**
 * @brief Split @p n bytes at @p l into words at single spaces.
 * @param l   the line
 * @param n   its bytes
 * @param w   takes each word's first byte
 * @param wn  takes each word's bytes
 * @param max the most words
 * @return the count of words, or max + 1 for more, or 0 for an empty word
 */
static unsigned words(const char *l, size_t n, const char **w, size_t *wn,
                      unsigned max)
{
    unsigned k = 0u;
    size_t start = 0u;
    for (size_t i = 0; i <= n; ++i) {
        if (i == n || l[i] == ' ') {
            if (i == start) {
                return 0u;
            }
            if (k == max) {
                return max + 1u;
            }
            w[k] = l + start;
            wn[k] = i - start;
            ++k;
            start = i + 1u;
        }
    }
    return k;
}

/**
 * @brief Whether @p n bytes are an id: `a-z`, `0-9`, `-`, 1 to PRN_ID_MAX.
 * @param t the text
 * @param n its bytes
 * @return true when they are
 */
static bool id_ok(const char *t, size_t n)
{
    if (n == 0u || n > PRN_ID_MAX) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        const char c = t[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) {
            return false;
        }
    }
    return true;
}

/**
 * @brief One `file` line into @p f.
 * @param l the line, after its `file ` word
 * @param n its bytes
 * @param f takes the file
 * @return false when the line is out of its form
 */
static bool file_line(const char *l, size_t n, prnb_file_t *f)
{
    const char *w[4];
    size_t wn[4];
    if (words(l, n, w, wn, 4u) != 4u || !id_ok(w[0], wn[0])) {
        return false;
    }
    uint32_t ver = 0u, len = 0u;
    if (!number(w[1], wn[1], 5u, &ver) || ver < 1u || ver > 65535u
        || !number(w[2], wn[2], 5u, &len) || len < 1u || len > PRN_FILE_MAX
        || wn[3] != (size_t)2u * FW_SHA256_BYTES) {
        return false;
    }
    for (size_t i = 0; i < FW_SHA256_BYTES; ++i) {
        const int hi = hex_digit(w[3][2u * i]);
        const int lo = hex_digit(w[3][2u * i + 1u]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        f->sha[i] = (uint8_t)((hi << 4) | lo);
    }
    memcpy(f->id, w[0], wn[0]);
    f->id[wn[0]] = '\0';
    f->version = (uint16_t)ver;
    f->len = len;
    return true;
}

/**
 * @brief Refuse: fill @p res and empty @p out.
 * @param res  the verdict
 * @param out  the files
 * @param e    why
 * @param line the bundle's line
 * @param file the file, or PRNB_FILES_MAX
 * @return false
 */
static bool refuse(prnb_res_t *res, prnb_t *out, prnb_err_t e, uint32_t line,
                   unsigned file)
{
    res->err = e;
    res->line = line;
    res->file = file;
    res->id[0] = '\0';
    if (file < out->n && file < PRNB_FILES_MAX) {
        memcpy(res->id, out->f[file].id, sizeof(res->id));
    }
    out->n = 0u;
    return false;
}

bool prnb_asset_name(fw_version_t v, char *out, size_t n)
{
    const int k = snprintf(out, n, "rcbench-printers-v%u.%u.%u.txt",
                           (unsigned)v.major, (unsigned)v.minor,
                           (unsigned)v.patch);
    return k > 0 && (size_t)k < n;
}

bool prnb_old_id(const char *name, char *id, size_t n)
{
    if (name == NULL || id == NULL) {
        return false;
    }
    const size_t k = strlen(name);
    static const char k_old[] = ".OLD";
    if (k <= 4u) {
        return false;
    }
    for (size_t i = 0; i < 4u; ++i) {
        const char c = name[k - 4u + i];
        const char u = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        if (u != k_old[i]) {
            return false;
        }
    }
    const size_t idn = k - 4u;
    if (!id_ok(name, idn) || idn + 1u > n) {
        return false;
    }
    memcpy(id, name, idn);
    id[idn] = '\0';
    return true;
}

bool prnb_file_name(const char *id, const char *ext, char *out, size_t n)
{
    const int k = snprintf(out, n, "%s%s", id, ext);
    return k > 0 && (size_t)k < n;
}

void prnb_err_code(prnb_err_t e, char out[4])
{
    const unsigned v = ((unsigned)e < (unsigned)PRNB_E_COUNT_OF) ? (unsigned)e
                                                                 : 0u;
    out[0] = 'B';
    out[1] = (char)('0' + v / 10u);
    out[2] = (char)('0' + v % 10u);
    out[3] = '\0';
}

/**
 * @brief The header line: form PRNB_FORMAT, release @p rel.
 * @param l   the line
 * @param n   its bytes
 * @param rel the release
 * @return PRNB_OK, PRNB_E_HEAD or PRNB_E_RELEASE
 */
static prnb_err_t header(const char *l, size_t n, fw_version_t rel)
{
    const size_t k = sizeof(HEAD_TEXT) - 1u;
    if (n <= k || memcmp(l, HEAD_TEXT, k) != 0) {
        return PRNB_E_HEAD;
    }
    /* The text before the number and the three numbers of 5 digits. */
    char full[sizeof(HEAD_TEXT) + 18u];
    (void)snprintf(full, sizeof(full), HEAD_TEXT "%u.%u.%u",
                   (unsigned)rel.major, (unsigned)rel.minor,
                   (unsigned)rel.patch);
    return line_is(l, n, full) ? PRNB_OK : PRNB_E_RELEASE;
}

/**
 * @brief Each block in turn, after the `file` lines.
 * @param r       the reader, at the first `begin`; @p l and @p len hold
 *                that line, taken already
 * @param l       the line taken
 * @param len     its bytes
 * @param have    whether a line was taken
 * @param scratch the spec for prn_parse()
 * @param out     the files
 * @param res     the verdict
 * @return true when every block holds
 */
static bool blocks(rd_t *r, const char *l, size_t len, bool have,
                   prn_spec_t *scratch, prnb_t *out, prnb_res_t *res)
{
    for (unsigned i = 0; i < out->n; ++i) {
        prnb_file_t *f = &out->f[i];
        char want[PRNB_LINE_MAX + 1u];
        (void)snprintf(want, sizeof(want), "begin %s", f->id);
        if (!have || !line_is(l, len, want)) {
            return refuse(res, out, PRNB_E_BEGIN, r->line + (have ? 0u : 1u),
                          i);
        }
        const uint32_t at = r->line + 1u;
        static const char k_end[] = "end-file\n";
        const size_t k_end_n = sizeof(k_end) - 1u;
        if (r->n - r->pos < (size_t)f->len + k_end_n
            || r->b[r->pos + f->len - 1u] != '\n'
            || memcmp(r->b + r->pos + f->len, k_end, k_end_n) != 0) {
            return refuse(res, out, PRNB_E_BLOCK, at, i);
        }
        f->off = (uint32_t)r->pos;
        uint8_t got[FW_SHA256_BYTES];
        fw_sha256(r->b + f->off, f->len, got);
        if (memcmp(got, f->sha, sizeof(got)) != 0) {
            return refuse(res, out, PRNB_E_HASH, at, i);
        }
        char name[PRNB_FILE_NAME_MAX];
        (void)prnb_file_name(f->id, ".prn", name, sizeof(name));
        if (!prn_parse((const char *)r->b + f->off, f->len, name, scratch,
                       &res->perr)) {
            return refuse(res, out, PRNB_E_FILE, at, i);
        }
        if (scratch->version != f->version) {
            return refuse(res, out, PRNB_E_VERSION, at, i);
        }
        /* The file's lines, then end-file. */
        for (size_t k = 0; k < f->len; ++k) {
            r->line += (r->b[r->pos + k] == '\n') ? 1u : 0u;
        }
        r->pos += f->len + k_end_n;
        r->line += 1u;
        have = next_line(r, &l, &len);
    }
    if (!have || !line_is(l, len, "end-bundle") || r->pos != r->n) {
        return refuse(res, out, PRNB_E_END, r->line + (have ? 0u : 1u),
                      PRNB_FILES_MAX);
    }
    return true;
}

bool prnb_read(const uint8_t *b, size_t n, fw_version_t rel,
               prn_spec_t *scratch, prnb_t *out, prnb_res_t *res)
{
    memset(out, 0, sizeof(*out));
    memset(res, 0, sizeof(*res));
    res->file = PRNB_FILES_MAX;
    if (b == NULL || n == 0u || n > PRNB_BYTES_MAX) {
        return refuse(res, out, PRNB_E_SIZE, 0u, PRNB_FILES_MAX);
    }
    rd_t r = { b, n, 0u, 0u };
    const char *l = NULL;
    size_t len = 0u;
    if (!next_line(&r, &l, &len)) {
        return refuse(res, out, PRNB_E_HEAD, 1u, PRNB_FILES_MAX);
    }
    const prnb_err_t he = header(l, len, rel);
    if (he != PRNB_OK) {
        return refuse(res, out, he, 1u, PRNB_FILES_MAX);
    }
    out->release = rel;
    bool have = next_line(&r, &l, &len);
    static const char k_file[] = "file ";
    const size_t k_file_n = sizeof(k_file) - 1u;
    while (have && len >= k_file_n && memcmp(l, k_file, k_file_n) == 0) {
        if (out->n == PRNB_FILES_MAX) {
            return refuse(res, out, PRNB_E_COUNT, r.line, PRNB_FILES_MAX);
        }
        prnb_file_t *f = &out->f[out->n];
        if (!file_line(l + k_file_n, len - k_file_n, f)) {
            return refuse(res, out, PRNB_E_INDEX, r.line, out->n);
        }
        for (unsigned i = 0; i < out->n; ++i) {
            if (strcmp(out->f[i].id, f->id) == 0) {
                return refuse(res, out, PRNB_E_TWICE, r.line, out->n);
            }
        }
        out->n += 1u;
        have = next_line(&r, &l, &len);
    }
    if (out->n == 0u) {
        return refuse(res, out, PRNB_E_COUNT, r.line + (have ? 0u : 1u),
                      PRNB_FILES_MAX);
    }
    if (!blocks(&r, l, len, have, scratch, out, res)) {
        return false;
    }
    res->err = PRNB_OK;
    res->line = 0u;
    return true;
}

prnb_card_t prnb_card_version(const char *txt, size_t n, const char *name,
                              prn_spec_t *scratch, uint16_t *version)
{
    prn_perr_t e;
    if (!prn_parse(txt, n, name, scratch, &e)) {
        return PRNB_CARD_REFUSED;
    }
    *version = scratch->version;
    return PRNB_CARD_VERSION;
}
