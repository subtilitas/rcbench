/**
 * @file test_prn_bundle.c
 * @brief The printer files' release bundle (shared/prnfiles): the strict
 *        read, every refusal with its code and line, the signature gate,
 *        the version rules of the card write, and `<id>.NEW` before the
 *        rename.
 *
 * The bundles are built here from protocols/printers/supvan-t50m-pro.prn
 * and copies of it under other ids and versions, in the form
 * tools/printer_bundle.py writes.  The card is a list of files in memory
 * that logs every call.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "base_sha256.h"
#include "prn_bundle.h"

static const fw_version_t REL = { 0u, 23u, 16u, 0u };
#define PRN_PATH "../../protocols/printers/supvan-t50m-pro.prn"

/* ------------------------------------------------------------ the files */

static char   g_base[PRN_FILE_MAX + 1u];
static size_t g_base_n;

/** The file of record with its comment lines left out, so 16 fit. */
static char   g_short[PRN_FILE_MAX + 1u];
static size_t g_short_n;

static prn_spec_t g_spec;

static void load_base(void)
{
    FILE *f = fopen(PRN_PATH, "rb");
    REQUIRE_ALLOC(f);
    g_base_n = fread(g_base, 1u, PRN_FILE_MAX, f);
    fclose(f);
    g_base[g_base_n] = '\0';
    size_t o = 0u;
    for (const char *p = g_base; *p != '\0';) {
        const char *e = strchr(p, '\n');
        const size_t k = (size_t)(e - p) + 1u;
        if (p[0] != '#') {
            memcpy(g_short + o, p, k);
            o += k;
        }
        p += k;
    }
    g_short_n = o;
    g_short[o] = '\0';
}

typedef struct {
    char   id[32];
    char   text[PRN_FILE_MAX + 64u];
    size_t n;
    unsigned version;   /* the `file` line's */
} item_t;

/* A copy of the short file with @p id and `version @p ver`. */
static void make_item(item_t *it, const char *id, unsigned ver)
{
    snprintf(it->id, sizeof(it->id), "%s", id);
    it->version = ver;
    size_t o = 0u;
    for (const char *p = g_short; *p != '\0';) {
        const char *e = strchr(p, '\n');
        const size_t k = (size_t)(e - p) + 1u;
        if (strncmp(p, "id ", 3u) == 0) {
            o += (size_t)sprintf(it->text + o, "id %s\n", id);
        } else if (strncmp(p, "version ", 8u) == 0) {
            o += (size_t)sprintf(it->text + o, "version %u\n", ver);
        } else {
            memcpy(it->text + o, p, k);
            o += k;
        }
        p += k;
    }
    it->n = o;
}

/* Replace the first @p from in an item's text with @p to. */
static void edit_item(item_t *it, const char *from, const char *to)
{
    char *at = strstr(it->text, from);
    REQUIRE_ALLOC(at);
    const size_t fn = strlen(from), tn = strlen(to);
    memmove(at + tn, at + fn, it->n - (size_t)(at - it->text) - fn + 1u);
    memcpy(at, to, tn);
    it->n = it->n - fn + tn;
}

/* ------------------------------------------------------------ the bundle */

#define BUNDLE_CAP (PRNB_BYTES_MAX + 4096u)
static uint8_t g_b[BUNDLE_CAP];
static size_t  g_bn;

static void put(const void *d, size_t n)
{
    REQUIRE_ALLOC(g_bn + n <= BUNDLE_CAP ? g_b : NULL);
    memcpy(g_b + g_bn, d, n);
    g_bn += n;
}

/* The line `begin <id>`. */
static void put_begin(const char *id)
{
    char line[64];
    const int k = snprintf(line, sizeof(line), "begin %s\n", id);
    put(line, (size_t)k);
}

/* The bundle of @p n items for release 0.23.16, as the tool writes it. */
static void build(const item_t *it, unsigned n)
{
    g_bn = 0u;
    put("rcbench printers, bundle 1, release v0.23.16\n", 44u + 1u);
    for (unsigned i = 0; i < n; ++i) {
        uint8_t h[BASE_SHA256_BYTES];
        base_sha256(it[i].text, it[i].n, h);
        char hex[2u * BASE_SHA256_BYTES + 1u];
        for (unsigned k = 0; k < BASE_SHA256_BYTES; ++k) {
            snprintf(hex + 2u * k, 3u, "%02x", h[k]);
        }
        char line[160];
        const int k = snprintf(line, sizeof(line), "file %s %u %zu %s\n",
                               it[i].id, it[i].version, it[i].n, hex);
        put(line, (size_t)k);
    }
    for (unsigned i = 0; i < n; ++i) {
        put_begin(it[i].id);
        put(it[i].text, it[i].n);
        put("end-file\n", 9u);
    }
    put("end-bundle\n", 11u);
}

/* Replace the first @p from in the bundle with @p to. */
static void edit_bundle(const char *from, const char *to)
{
    uint8_t *at = NULL;
    const size_t fn = strlen(from), tn = strlen(to);
    for (size_t i = 0; i + fn <= g_bn; ++i) {
        if (memcmp(g_b + i, from, fn) == 0) {
            at = g_b + i;
            break;
        }
    }
    REQUIRE_ALLOC(at);
    memmove(at + tn, at + fn, g_bn - (size_t)(at - g_b) - fn);
    memcpy(at, to, tn);
    g_bn = g_bn - fn + tn;
}

static item_t g_it[17];

/* Two files: a2 version 2 and supvan-t50m-pro version 1. */
static void two_files(void)
{
    make_item(&g_it[0], "a2", 2u);
    make_item(&g_it[1], "supvan-t50m-pro", 1u);
    build(g_it, 2u);
}

static prnb_t     g_bl;
static prnb_res_t g_res;

static bool read_it(void)
{
    return prnb_read(g_b, g_bn, REL, &g_spec, &g_bl, &g_res);
}

/* ------------------------------------------------------------- the card */

#define CARD_FILES 20
typedef struct {
    char    name[PRNB_FILE_NAME_MAX];
    uint8_t d[PRN_FILE_MAX + 64u];
    size_t  n;
    bool    used;
} cfile_t;

static struct {
    cfile_t f[CARD_FILES];
    char    log[2048];
    bool    card_error;
    char    fail_write[PRNB_FILE_NAME_MAX];
    char    fail_rename[PRNB_FILE_NAME_MAX];
    unsigned calls;
} g_card;

static cfile_t *find(const char *name)
{
    for (unsigned i = 0; i < CARD_FILES; ++i) {
        if (g_card.f[i].used && strcmp(g_card.f[i].name, name) == 0) {
            return &g_card.f[i];
        }
    }
    return NULL;
}

static void logf_(const char *op, const char *a)
{
    const size_t o = strlen(g_card.log);
    snprintf(g_card.log + o, sizeof(g_card.log) - o, "%s %s;", op, a);
    g_card.calls += 1u;
}

static cfile_t *put_file(const char *name, const void *d, size_t n)
{
    cfile_t *f = find(name);
    for (unsigned i = 0; f == NULL && i < CARD_FILES; ++i) {
        if (!g_card.f[i].used) {
            f = &g_card.f[i];
        }
    }
    REQUIRE_ALLOC(f);
    f->used = true;
    snprintf(f->name, sizeof(f->name), "%s", name);
    memcpy(f->d, d, n);
    f->n = n;
    return f;
}

static prn_spec_t g_card_spec;

static prnb_card_t c_card(void *ctx, const char *name, uint16_t *version)
{
    (void)ctx;
    logf_("C", name);
    if (g_card.card_error) {
        return PRNB_CARD_ERROR;
    }
    const cfile_t *f = find(name);
    if (f == NULL) {
        return PRNB_CARD_NONE;
    }
    return prnb_card_version((const char *)f->d, f->n, name, &g_card_spec,
                             version);
}

static bool c_write(void *ctx, const char *name, const uint8_t *d, size_t n)
{
    (void)ctx;
    logf_("W", name);
    if (strcmp(name, g_card.fail_write) == 0) {
        put_file(name, d, n / 2u);   /* a part on the card */
        return false;
    }
    put_file(name, d, n);
    return true;
}

static bool c_rename(void *ctx, const char *from, const char *to)
{
    (void)ctx;
    logf_("R", to);
    cfile_t *f = find(from);
    /* FatFs renames over no file: a file named @p to refuses it. */
    if (f == NULL || find(to) != NULL
        || strcmp(from, g_card.fail_rename) == 0) {
        return false;
    }
    snprintf(f->name, sizeof(f->name), "%s", to);
    return true;
}

static void c_remove(void *ctx, const char *name)
{
    (void)ctx;
    logf_("D", name);
    cfile_t *f = find(name);
    if (f != NULL) {
        f->used = false;
    }
}

static const prnb_io_t k_io = { c_card, c_write, c_rename, c_remove, NULL };

static void card_fresh(void)
{
    memset(&g_card, 0, sizeof(g_card));
}

static prnb_sum_t g_sum;

static bool take(fw_sig_t sig)
{
    return prnb_take(g_b, g_bn, REL, sig, &g_spec, &k_io, &g_bl, &g_res,
                     &g_sum);
}

/* ---------------------------------------------------------------- read */

TEST_CASE(a_bundle_of_two_files_reads_each_file_at_its_place)
{
    two_files();
    CHECK(read_it());
    CHECK_EQ(g_res.err, PRNB_OK);
    CHECK_EQ(g_bl.n, 2u);
    CHECK_EQ(g_bl.release.patch, 16u);
    CHECK_STR_EQ(g_bl.f[0].id, "a2");
    CHECK_EQ(g_bl.f[0].version, 2u);
    CHECK_STR_EQ(g_bl.f[1].id, "supvan-t50m-pro");
    for (unsigned i = 0; i < 2u; ++i) {
        CHECK_EQ(g_bl.f[i].len, g_it[i].n);
        CHECK_EQ(memcmp(g_b + g_bl.f[i].off, g_it[i].text, g_it[i].n), 0);
    }
}

TEST_CASE(the_file_of_record_whole_reads_as_it_is)
{
    item_t *it = &g_it[0];
    snprintf(it->id, sizeof(it->id), "supvan-t50m-pro");
    memcpy(it->text, g_base, g_base_n);
    it->n = g_base_n;
    it->version = 1u;
    build(it, 1u);
    CHECK(read_it());
    CHECK_EQ(g_bl.f[0].len, g_base_n);
}

TEST_CASE(sixteen_files_fit_and_the_seventeenth_is_b05)
{
    for (unsigned i = 0; i < 17u; ++i) {
        char id[8];
        snprintf(id, sizeof(id), "p%02u", i);
        make_item(&g_it[i], id, 1u);
    }
    build(g_it, 16u);
    CHECK(g_bn <= PRNB_BYTES_MAX);
    CHECK(read_it());
    CHECK_EQ(g_bl.n, 16u);
    build(g_it, 17u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_COUNT);
    CHECK_EQ(g_res.line, 18u);
    CHECK_EQ(g_bl.n, 0u);
}

TEST_CASE(the_size_limit_holds_at_its_byte)
{
    CHECK(!prnb_read(g_b, 0u, REL, &g_spec, &g_bl, &g_res));
    CHECK_EQ(g_res.err, PRNB_E_SIZE);
    CHECK(!prnb_read(NULL, 10u, REL, &g_spec, &g_bl, &g_res));
    CHECK_EQ(g_res.err, PRNB_E_SIZE);
    memset(g_b, 'x', PRNB_BYTES_MAX + 1u);
    CHECK(!prnb_read(g_b, PRNB_BYTES_MAX + 1u, REL, &g_spec, &g_bl, &g_res));
    CHECK_EQ(g_res.err, PRNB_E_SIZE);
    /* At the limit the size passes and the header is read. */
    CHECK(!prnb_read(g_b, PRNB_BYTES_MAX, REL, &g_spec, &g_bl, &g_res));
    CHECK_EQ(g_res.err, PRNB_E_HEAD);
}

typedef struct {
    const char *from, *to;
    prnb_err_t  err;
    uint32_t    line;
} edit_t;

/* Each change to the two-file bundle, and the code and line it gets.
 * Line 1 header, 2 and 3 the file lines, 4 begin a2, 5 its first line. */
static const edit_t k_edits[] = {
    { "rcbench printers, bundle 1", "rcbench printers, bundle 2",
      PRNB_E_HEAD, 1u },
    { "rcbench printers", "Rcbench printers", PRNB_E_HEAD, 1u },
    { "release v0.23.16\n", "release 0.23.16\n", PRNB_E_HEAD, 1u },
    { "release v0.23.16\n", "release v0.23.16\r\n", PRNB_E_HEAD, 1u },
    { "release v0.23.16", "release v0.23.15", PRNB_E_RELEASE, 1u },
    { "release v0.23.16", "release v0.23.160", PRNB_E_RELEASE, 1u },
    { "file a2 2 ", "file a2 0 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2 65536 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2 02 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2  2 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file A2 2 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2_ 2 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a23456789012345678901234 2 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2 2 0 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2 2 8193 ", PRNB_E_INDEX, 2u },
    { "file a2 2 ", "file a2 2 9 x ", PRNB_E_INDEX, 2u },
    { "file supvan-t50m-pro", "file a2", PRNB_E_TWICE, 3u },
    { "begin a2\n", "begin supvan-t50m-pro\n", PRNB_E_BEGIN, 4u },
    { "begin a2\n", "begin  a2\n", PRNB_E_BEGIN, 4u },
    { "end-file\nbegin", "end-file\nend-file\nbegin", PRNB_E_BEGIN, 0u },
    { "end-file\n", "end-file \n", PRNB_E_BLOCK, 5u },
    { "end-file\n", "xend-file\n", PRNB_E_BLOCK, 5u },
    { "label feed top", "label feed tip", PRNB_E_HASH, 5u },
    { "end-bundle\n", "end-bundle\nx", PRNB_E_END, 0u },
    { "end-bundle\n", "end-bundle", PRNB_E_END, 0u },
    { "end-bundle\n", "end-bundles\n", PRNB_E_END, 0u },
    { "end-bundle\n", "", PRNB_E_END, 0u },
};

TEST_CASE(every_change_to_the_form_is_refused_with_its_code_and_line)
{
    for (unsigned i = 0; i < sizeof(k_edits) / sizeof(k_edits[0]); ++i) {
        two_files();
        edit_bundle(k_edits[i].from, k_edits[i].to);
        const bool ok = read_it();
        if (ok || g_res.err != k_edits[i].err
            || (k_edits[i].line != 0u && g_res.line != k_edits[i].line)) {
            T_FAIL("edit %u (%s -> %s): ok %d, B%02u line %u", i,
                   k_edits[i].from, k_edits[i].to, ok, (unsigned)g_res.err,
                   (unsigned)g_res.line);
        }
        CHECK_EQ(g_bl.n, 0u);
    }
}

/* The `file` line's byte count at 0, at PRN_FILE_MAX + 1 and one off the
 * block's: B04, B04 and B08. */
TEST_CASE(the_byte_count_holds_to_its_range_and_to_the_block)
{
    char from[32], to[32];
    static const char *const k_to[] = { "0", "8193", "" };
    static const prnb_err_t k_err[] = { PRNB_E_INDEX, PRNB_E_INDEX,
                                        PRNB_E_BLOCK };
    for (unsigned i = 0; i < 3u; ++i) {
        two_files();
        snprintf(from, sizeof(from), " 2 %zu ", g_it[0].n);
        if (i < 2u) {
            snprintf(to, sizeof(to), " 2 %s ", k_to[i]);
        } else {
            snprintf(to, sizeof(to), " 2 %zu ", g_it[0].n - 1u);
        }
        edit_bundle(from, to);
        CHECK(!read_it());
        CHECK_EQ(g_res.err, k_err[i]);
    }
}

TEST_CASE(no_file_line_is_b05_on_the_line_after_the_header)
{
    g_bn = 0u;
    put("rcbench printers, bundle 1, release v0.23.16\nend-bundle\n", 56u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_COUNT);
    CHECK_EQ(g_res.line, 2u);
    g_bn = 0u;
    put("rcbench printers, bundle 1, release v0.23.16\n", 45u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_COUNT);
}

TEST_CASE(a_file_the_reader_refuses_is_b10_with_its_own_code)
{
    two_files();
    edit_item(&g_it[1], "mtu_min 131", "mtu_min 99999");
    build(g_it, 2u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_FILE);
    CHECK_EQ(g_res.file, 1u);
    CHECK_EQ(g_res.perr.code, 7u);
    CHECK(g_res.perr.line > 0u);
    CHECK_STR_EQ(g_res.id, "supvan-t50m-pro");
    /* An id other than its block's: the reader's E17. */
    two_files();
    edit_item(&g_it[0], "id a2", "id a3");
    build(g_it, 2u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_FILE);
    CHECK_EQ(g_res.perr.code, 17u);
}

TEST_CASE(a_version_other_than_the_file_line_is_b11)
{
    two_files();
    g_it[0].version = 3u;   /* the file says 2 */
    build(g_it, 2u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_VERSION);
    CHECK_EQ(g_res.file, 0u);
}

TEST_CASE(a_block_without_its_last_line_end_or_cut_short_is_b08)
{
    two_files();
    g_it[1].n -= 1u;   /* the file's last LF left out */
    build(g_it, 2u);
    CHECK(!read_it());
    CHECK_EQ(g_res.err, PRNB_E_BLOCK);
    CHECK_EQ(g_res.file, 1u);
    two_files();
    g_bn -= 20u;       /* the bundle cut inside the last block's tail */
    CHECK(!read_it());
    CHECK(g_res.err == PRNB_E_BLOCK || g_res.err == PRNB_E_END);
}

TEST_CASE(names_and_codes)
{
    char n[PRNB_NAME_MAX];
    CHECK(prnb_asset_name(REL, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-printers-v0.23.16.txt");
    CHECK(prnb_asset_name((fw_version_t){ 65535u, 65535u, 65535u, 255u }, n,
                          sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-printers-v65535.65535.65535-rc255.txt");
    CHECK_EQ(strlen(n) + 1u, PRNB_NAME_MAX);
    CHECK(prnb_asset_name((fw_version_t){ 0u, 24u, 0u, 1u }, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-printers-v0.24.0-rc1.txt");
    CHECK(!prnb_asset_name(REL, n, 29u));
    CHECK(prnb_asset_name(REL, n, 30u));
    char c[4];
    prnb_err_code(PRNB_E_SIZE, c);
    CHECK_STR_EQ(c, "B01");
    prnb_err_code(PRNB_E_SIG, c);
    CHECK_STR_EQ(c, "B14");
    prnb_err_code(PRNB_E_COUNT_OF, c);
    CHECK_STR_EQ(c, "B00");
    char f[PRNB_FILE_NAME_MAX];
    CHECK(prnb_file_name("a23456789012345678901-3", ".NEW", f, sizeof(f)));
    CHECK_STR_EQ(f, "a23456789012345678901-3.NEW");
}

/* --------------------------------------------------------------- take */

TEST_CASE(without_a_signature_that_verifies_nothing_is_written)
{
    static const fw_sig_t k_sig[] = { FW_SIG_NONE, FW_SIG_FORM, FW_SIG_KEY,
                                      FW_SIG_BAD };
    for (unsigned i = 0; i < 4u; ++i) {
        two_files();
        card_fresh();
        CHECK(!take(k_sig[i]));
        CHECK_EQ(g_res.err, i == 0u ? PRNB_E_UNSIGNED : PRNB_E_SIG);
        CHECK_EQ(g_card.calls, 0u);
        CHECK_EQ(g_sum.written, 0u);
        CHECK_EQ(g_bl.n, 0u);
    }
}

TEST_CASE(a_refused_bundle_writes_nothing_even_signed)
{
    two_files();
    edit_bundle("label feed top", "label feed tip");
    card_fresh();
    CHECK(!take(FW_SIG_OK));
    CHECK_EQ(g_res.err, PRNB_E_HASH);
    CHECK_EQ(g_card.calls, 0u);
}

TEST_CASE(a_file_goes_to_new_then_over_its_name)
{
    two_files();
    card_fresh();
    CHECK(take(FW_SIG_OK));
    CHECK_STR_EQ(g_card.log,
                 "C a2.prn;C a2.OLD;D a2.NEW;D a2.OLD;W a2.NEW;R a2.prn;"
                 "C supvan-t50m-pro.prn;C supvan-t50m-pro.OLD;"
                 "D supvan-t50m-pro.NEW;D supvan-t50m-pro.OLD;"
                 "W supvan-t50m-pro.NEW;R supvan-t50m-pro.prn;");
    CHECK_EQ(g_sum.written, 2u);
    CHECK_EQ(g_sum.act[0], PRNB_ACT_WRITTEN);
    const cfile_t *f = find("a2.prn");
    CHECK(f != NULL);
    CHECK(f != NULL && f->n == g_it[0].n
          && memcmp(f->d, g_it[0].text, f->n) == 0);
    CHECK(find("a2.NEW") == NULL);
}

/* The version table of the card write, row by row: none, lower, same,
 * higher, refused, the card not answering. */
TEST_CASE(the_card_version_decides_each_file)
{
    item_t card;
    two_files();   /* a2 v2 */
    static const struct {
        int        card_ver;   /* -1 none, 0 a refused file */
        prnb_act_t act;
    } k_rows[] = {
        { -1, PRNB_ACT_WRITTEN }, { 1, PRNB_ACT_WRITTEN },
        { 2, PRNB_ACT_SAME },     { 3, PRNB_ACT_NEWER },
        { 0, PRNB_ACT_REFUSED },
    };
    for (unsigned r = 0; r < sizeof(k_rows) / sizeof(k_rows[0]); ++r) {
        card_fresh();
        if (k_rows[r].card_ver >= 1) {
            make_item(&card, "a2", (unsigned)k_rows[r].card_ver);
            edit_item(&card, "name T50M PRO", "name CARD COPY");
            put_file("a2.prn", card.text, card.n);
        } else if (k_rows[r].card_ver == 0) {
            put_file("a2.prn", "rcbench printer, format 1\nid a2\n", 32u);
        }
        CHECK(take(FW_SIG_OK));
        if (g_sum.act[0] != k_rows[r].act) {
            T_FAIL("row %u: act %u, want %u", r, g_sum.act[0],
                   (unsigned)k_rows[r].act);
        }
        const cfile_t *f = find("a2.prn");
        const bool kept = k_rows[r].act != PRNB_ACT_WRITTEN;
        CHECK(f != NULL);
        if (f != NULL && kept) {
            /* The card's own file, byte for byte. */
            CHECK(f->n != g_it[0].n
                  || memcmp(f->d, g_it[0].text, f->n) != 0);
        }
        if (k_rows[r].act == PRNB_ACT_SAME || k_rows[r].act == PRNB_ACT_NEWER) {
            CHECK_EQ(g_sum.card_ver[0], (unsigned)k_rows[r].card_ver);
        }
        CHECK_EQ(g_sum.written + g_sum.kept + g_sum.failed, 2u);
        CHECK_EQ(prnb_sum_good(&g_sum), k_rows[r].act != PRNB_ACT_REFUSED);
    }
    card_fresh();
    g_card.card_error = true;
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_FAILED);
    CHECK_EQ(g_sum.failed, 2u);
    CHECK(!prnb_sum_good(&g_sum));
    CHECK(strstr(g_card.log, "W ") == NULL);
    memset(&g_sum, 0, sizeof(g_sum));
    g_sum.act[1] = (uint8_t)PRNB_ACT_BACKUP;
    CHECK(!prnb_sum_good(&g_sum));
}

TEST_CASE(files_of_other_ids_stay)
{
    two_files();
    card_fresh();
    put_file("mine.prn", "my own", 6u);
    put_file("notes.txt", "x", 1u);
    CHECK(take(FW_SIG_OK));
    const cfile_t *f = find("mine.prn");
    CHECK(f != NULL && f->n == 6u && memcmp(f->d, "my own", 6u) == 0);
    CHECK(find("notes.txt") != NULL);
    CHECK(strstr(g_card.log, "mine") == NULL);
}

TEST_CASE(a_failed_write_or_rename_removes_new_and_keeps_the_old_file)
{
    item_t card;
    make_item(&card, "a2", 1u);
    two_files();
    card_fresh();
    put_file("a2.prn", card.text, card.n);
    snprintf(g_card.fail_write, sizeof(g_card.fail_write), "a2.NEW");
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_FAILED);
    CHECK_EQ(g_sum.act[1], PRNB_ACT_WRITTEN);   /* the next file still */
    CHECK(find("a2.NEW") == NULL);
    const cfile_t *f = find("a2.prn");
    CHECK(f != NULL && f->n == card.n && memcmp(f->d, card.text, f->n) == 0);
    CHECK(strstr(g_card.log, "W a2.NEW;D a2.NEW;") != NULL);

    /* The new file's rename fails after the old one moved aside: the
     * old one gets its name back. */
    card_fresh();
    put_file("a2.prn", card.text, card.n);
    snprintf(g_card.fail_rename, sizeof(g_card.fail_rename), "a2.NEW");
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_FAILED);
    CHECK(find("a2.NEW") == NULL);
    CHECK(find("a2.OLD") == NULL);
    f = find("a2.prn");
    CHECK(f != NULL && f->n == card.n && memcmp(f->d, card.text, f->n) == 0);
    CHECK(strstr(g_card.log, "W a2.NEW;R a2.OLD;R a2.prn;R a2.prn;D a2.NEW;")
          != NULL);

    /* Moving the old file aside fails: nothing else is renamed. */
    card_fresh();
    put_file("a2.prn", card.text, card.n);
    snprintf(g_card.fail_rename, sizeof(g_card.fail_rename), "a2.prn");
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_FAILED);
    CHECK(find("a2.NEW") == NULL);
    f = find("a2.prn");
    CHECK(f != NULL && f->n == card.n && memcmp(f->d, card.text, f->n) == 0);
}

/* A lower version on the card is replaced through `.OLD`, which goes once
 * the new file has the name; a `.OLD` a cut left is removed first. */
TEST_CASE(a_lower_version_moves_aside_until_the_new_file_has_its_name)
{
    item_t card;
    make_item(&card, "a2", 1u);
    two_files();
    card_fresh();
    put_file("a2.prn", card.text, card.n);
    put_file("a2.OLD", "stale", 5u);
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_WRITTEN);
    CHECK(strstr(g_card.log, "C a2.prn;D a2.NEW;D a2.OLD;W a2.NEW;"
                             "R a2.OLD;R a2.prn;D a2.OLD;") != NULL);
    const cfile_t *f = find("a2.prn");
    CHECK(f != NULL && f->n == g_it[0].n
          && memcmp(f->d, g_it[0].text, f->n) == 0);
    CHECK(find("a2.OLD") == NULL);
    CHECK(find("a2.NEW") == NULL);
}

TEST_CASE(a_second_take_of_the_same_bundle_writes_nothing)
{
    two_files();
    card_fresh();
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.written, 2u);
    g_card.log[0] = '\0';
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.written, 0u);
    CHECK_EQ(g_sum.kept, 2u);
    CHECK(strstr(g_card.log, "W ") == NULL);
}

/* A cut left `a2.OLD` (version 3) and `a2.NEW` and no `a2.prn`: the next
 * fetch gives `.OLD` its name back, removes `.NEW`, and then keeps the
 * higher version; `prnb_recover()` alone does the same for the index. */
TEST_CASE(a_cut_after_the_move_aside_gets_the_old_file_back)
{
    item_t card;
    make_item(&card, "a2", 3u);
    two_files();
    card_fresh();
    put_file("a2.OLD", card.text, card.n);
    put_file("a2.NEW", "half", 4u);
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_NEWER);
    const cfile_t *f = find("a2.prn");
    CHECK(f != NULL && f->n == card.n && memcmp(f->d, card.text, f->n) == 0);
    CHECK(find("a2.OLD") == NULL);
    CHECK(find("a2.NEW") == NULL);

    card_fresh();
    put_file("a2.OLD", card.text, card.n);
    uint16_t v = 0u;
    CHECK_EQ(prnb_recover("a2", &k_io, &v), PRNB_CARD_VERSION);
    CHECK_EQ(v, 3u);
    CHECK(find("a2.prn") != NULL);
    /* With `a2.prn` there, `.OLD` is not touched by the recovery. */
    card_fresh();
    put_file("a2.prn", card.text, card.n);
    put_file("a2.OLD", "older", 5u);
    CHECK_EQ(prnb_recover("a2", &k_io, &v), PRNB_CARD_VERSION);
    CHECK(find("a2.OLD") != NULL);
}

/* A backup that cannot get its name back is never written over: the
 * rename of `a2.OLD` fails, so `a2` is BACKUP, counted as failed, and
 * nothing is written for it; the next file still is. */
TEST_CASE(a_backup_that_cannot_be_restored_is_left_alone)
{
    item_t card;
    make_item(&card, "a2", 1u);
    two_files();
    card_fresh();
    put_file("a2.OLD", card.text, card.n);
    snprintf(g_card.fail_rename, sizeof(g_card.fail_rename), "a2.OLD");
    CHECK(take(FW_SIG_OK));
    CHECK_EQ(g_sum.act[0], PRNB_ACT_BACKUP);
    CHECK_EQ(g_sum.act[1], PRNB_ACT_WRITTEN);
    CHECK_EQ(g_sum.failed, 1u);
    CHECK_EQ(g_sum.written, 1u);
    CHECK(strstr(g_card.log, "W a2.NEW") == NULL);
    CHECK(find("a2.prn") == NULL);
    const cfile_t *f = find("a2.OLD");
    CHECK(f != NULL && f->n == card.n && memcmp(f->d, card.text, f->n) == 0);
    uint16_t v = 0u;
    CHECK_EQ(prnb_recover("a2", &k_io, &v), PRNB_CARD_BACKUP);
    CHECK(find("a2.OLD") != NULL);
}

/* The card scan finds `.OLD` files by a folded suffix; the id before it
 * holds to the id rule. */
TEST_CASE(an_old_files_name_gives_its_id)
{
    char id[PRN_ID_MAX + 1u];
    CHECK(prnb_old_id("supvan-t50m-pro.OLD", id, sizeof(id)));
    CHECK_STR_EQ(id, "supvan-t50m-pro");
    CHECK(prnb_old_id("a2.old", id, sizeof(id)));
    CHECK_STR_EQ(id, "a2");
    CHECK(prnb_old_id("a23456789012345678901-3.OLD", id, sizeof(id)));
    CHECK(!prnb_old_id("a234567890123456789012-4.OLD", id, sizeof(id)));
    CHECK(!prnb_old_id(".OLD", id, sizeof(id)));
    CHECK(!prnb_old_id("a2.NEW", id, sizeof(id)));
    CHECK(!prnb_old_id("a2.prn", id, sizeof(id)));
    CHECK(!prnb_old_id("A2.OLD", id, sizeof(id)));
    CHECK(!prnb_old_id("a 2.OLD", id, sizeof(id)));
    CHECK(!prnb_old_id("OLD", id, sizeof(id)));
    CHECK(!prnb_old_id("a2.OLD", id, 2u));
    CHECK(!prnb_old_id(NULL, id, sizeof(id)));
}

/* The fetch's card job and the folder read's recovery hold the folder one
 * at a time: the second asker is refused until the first gives it back. */
TEST_CASE(the_folder_claim_admits_one_job_at_a_time)
{
    static prnb_claim_t c;
    CHECK(prnb_claim_take(&c));
    CHECK(!prnb_claim_take(&c));
    CHECK(!prnb_claim_take(&c));
    prnb_claim_give(&c);
    CHECK(prnb_claim_take(&c));
    prnb_claim_give(&c);
    prnb_claim_give(&c);   /* a second give leaves it free */
    CHECK(prnb_claim_take(&c));
}

/* The folder read waits whole while a fetch holds the folder: its wish
 * stays and the read runs once the fetch gives the folder back; then the
 * read holds it and a fetch waits. */
TEST_CASE(the_folder_read_waits_whole_while_a_fetch_holds_the_folder)
{
    static prnb_claim_t c;
    static atomic_bool want;
    atomic_store(&want, false);
    CHECK(!prnb_scan_due(&want, &c));          /* nothing wanted */
    CHECK(prnb_claim_take(&c));                /* the fetch writes */
    atomic_store(&want, true);
    CHECK(!prnb_scan_due(&want, &c));
    CHECK(!prnb_scan_due(&want, &c));
    CHECK(atomic_load(&want));                 /* still wanted */
    prnb_claim_give(&c);                       /* the fetch ends */
    CHECK(prnb_scan_due(&want, &c));
    CHECK(!atomic_load(&want));
    CHECK(!prnb_claim_take(&c));               /* the read holds it */
    CHECK(!prnb_scan_due(&want, &c));
    prnb_claim_give(&c);
    CHECK(prnb_claim_take(&c));
    prnb_claim_give(&c);
}

/* A share refuses while a job holds the folder whole, and a whole take
 * refuses while a share holds it: the driver's read and each FILES call
 * wait out the fetch and the folder read, and they wait out the shares. */
TEST_CASE(shares_and_whole_takes_of_the_folder_exclude_each_other)
{
    static prnb_claim_t c;
    CHECK(prnb_claim_share(&c));
    CHECK(prnb_claim_share(&c));
    CHECK(!prnb_claim_take(&c));       /* the fetch waits for the shares */
    prnb_claim_unshare(&c);
    CHECK(!prnb_claim_take(&c));
    prnb_claim_unshare(&c);
    CHECK(prnb_claim_take(&c));        /* the fetch writes */
    CHECK(!prnb_claim_share(&c));      /* FILES answers busy */
    prnb_claim_unshare(&c);            /* no share: changes nothing */
    CHECK(!prnb_claim_share(&c));
    prnb_claim_give(&c);
    CHECK(prnb_claim_share(&c));
    prnb_claim_give(&c);               /* not taken whole: changes nothing */
    CHECK(!prnb_claim_take(&c));
    prnb_claim_unshare(&c);
    CHECK(prnb_claim_take(&c));
    prnb_claim_give(&c);
}

/* The calls that need a share: the folder and the places in it, case
 * folded; a rename or a remove also of a folder above it. */
TEST_CASE(a_call_needs_a_share_in_the_folder_and_moving_one_above_it)
{
    static const char *const k = "BENCH/PRINTER/CONF";
    CHECK(prnb_path_in_folder(k, "BENCH/PRINTER/CONF", false));
    CHECK(prnb_path_in_folder(k, "bench/printer/conf/a2.prn", false));
    CHECK(prnb_path_in_folder(k, "BENCH/PRINTER/CONF/a2.OLD", false));
    CHECK(!prnb_path_in_folder(k, "BENCH/PRINTER/CONFX/a.prn", false));
    CHECK(!prnb_path_in_folder(k, "BENCH/PRINTER", false));
    CHECK(!prnb_path_in_folder(k, "BENCH/ESC/CONF/a.json", false));
    CHECK(!prnb_path_in_folder(k, "", false));
    CHECK(prnb_path_in_folder(k, "BENCH/PRINTER", true));
    CHECK(prnb_path_in_folder(k, "bench", true));
    CHECK(prnb_path_in_folder(k, "BENCH/PRINTER/CONF/x", true));
    CHECK(!prnb_path_in_folder(k, "BENCH/PRINT", true));
    CHECK(!prnb_path_in_folder(k, "USER/LOGS/a.csv", true));
    CHECK(!prnb_path_in_folder(NULL, "BENCH", true));
    CHECK(!prnb_path_in_folder(k, NULL, true));
}

int main(void)
{
    load_base();
    RUN(a_bundle_of_two_files_reads_each_file_at_its_place);
    RUN(the_file_of_record_whole_reads_as_it_is);
    RUN(sixteen_files_fit_and_the_seventeenth_is_b05);
    RUN(the_size_limit_holds_at_its_byte);
    RUN(every_change_to_the_form_is_refused_with_its_code_and_line);
    RUN(the_byte_count_holds_to_its_range_and_to_the_block);
    RUN(no_file_line_is_b05_on_the_line_after_the_header);
    RUN(a_file_the_reader_refuses_is_b10_with_its_own_code);
    RUN(a_version_other_than_the_file_line_is_b11);
    RUN(a_block_without_its_last_line_end_or_cut_short_is_b08);
    RUN(names_and_codes);
    RUN(without_a_signature_that_verifies_nothing_is_written);
    RUN(a_refused_bundle_writes_nothing_even_signed);
    RUN(a_file_goes_to_new_then_over_its_name);
    RUN(the_card_version_decides_each_file);
    RUN(files_of_other_ids_stay);
    RUN(a_failed_write_or_rename_removes_new_and_keeps_the_old_file);
    RUN(a_second_take_of_the_same_bundle_writes_nothing);
    RUN(a_lower_version_moves_aside_until_the_new_file_has_its_name);
    RUN(a_cut_after_the_move_aside_gets_the_old_file_back);
    RUN(an_old_files_name_gives_its_id);
    RUN(a_backup_that_cannot_be_restored_is_left_alone);
    RUN(the_folder_read_waits_whole_while_a_fetch_holds_the_folder);
    RUN(shares_and_whole_takes_of_the_folder_exclude_each_other);
    RUN(a_call_needs_a_share_in_the_folder_and_moving_one_above_it);
    RUN(the_folder_claim_admits_one_job_at_a_time);
    return test_summary("prn_bundle");
}
