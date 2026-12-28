/**
 * @file
 * @brief The node core's settings records (shared/ncore/ncore_store.c).
 *
 * The failures this is about: a buffer of the wrong size handed to the
 * backend (a u16 read into one byte, a blob cut short), a text written
 * past its NUL or longer than its record, a text that comes back without
 * its NUL taken as a name, and a record with a key NVS refuses.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "ncore_store.h"
#include "store_fake.h"

#include <stdint.h>
#include <string.h>

/** A RAM backend: one value, what the last call saw. */
typedef struct {
    uint8_t val[32];   /**< the stored bytes */
    size_t  len;       /**< their count, 0 none */
    size_t  last_n;    /**< n of the last call */
    int     calls;     /**< backend calls */
    bool    fail;      /**< every call fails */
} fake_t;

static ncore_read_t fake_get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    fake_t *f = ctx;
    (void)r;
    f->calls++;
    f->last_n = n;
    if (f->fail || f->len > n) {
        return NCORE_READ_ERROR;
    }
    if (f->len == 0u) {
        return NCORE_READ_NONE;
    }
    memcpy(buf, f->val, f->len);
    return NCORE_READ_OK;
}

static bool fake_set(void *ctx, const ncore_rec_t *r, const void *buf, size_t n)
{
    fake_t *f = ctx;
    (void)r;
    f->calls++;
    f->last_n = n;
    if (f->fail || n > sizeof f->val) {
        return false;
    }
    memcpy(f->val, buf, n);
    f->len = n;
    return true;
}

static bool fake_erase(void *ctx, const ncore_rec_t *r)
{
    fake_t *f = ctx;
    (void)r;
    f->calls++;
    f->len = 0u;
    return !f->fail;
}

static const ncore_rec_t k_name = { "node", "name", NCORE_REC_STR, 16u };
static const ncore_rec_t k_shunt = { "pwr", "shunt_uohm", NCORE_REC_U16, 0u };
static const ncore_rec_t k_lang = { "node", "lang", NCORE_REC_U8, 0u };
static const ncore_rec_t k_panel = { "dial", "panel", NCORE_REC_BLOB, 7u };

TEST_CASE(a_record_needs_names_nvs_takes_and_a_size)
{
    CHECK(ncore_rec_ok(&k_name));
    CHECK(ncore_rec_ok(&k_shunt));
    CHECK(ncore_rec_ok(&k_panel));
    const ncore_rec_t long_key = { "node", "sixteen_chars_xx", NCORE_REC_U8, 0u };
    const ncore_rec_t key15 = { "node", "fifteen_chars_x", NCORE_REC_U8, 0u };
    const ncore_rec_t empty = { "", "k", NCORE_REC_U8, 0u };
    const ncore_rec_t no_ns = { NULL, "k", NCORE_REC_U8, 0u };
    const ncore_rec_t str0 = { "node", "k", NCORE_REC_STR, 0u };
    const ncore_rec_t blob0 = { "node", "k", NCORE_REC_BLOB, 0u };
    const ncore_rec_t kind9 = { "node", "k", (ncore_rec_kind_t)9, 4u };
    CHECK(!ncore_rec_ok(&long_key));
    CHECK(ncore_rec_ok(&key15));
    CHECK(!ncore_rec_ok(&empty));
    CHECK(!ncore_rec_ok(&no_ns));
    CHECK(!ncore_rec_ok(&str0));
    CHECK(!ncore_rec_ok(&blob0));
    CHECK(!ncore_rec_ok(&kind9));
    CHECK(!ncore_rec_ok(NULL));
}

TEST_CASE(each_kind_takes_its_own_size_only)
{
    CHECK(ncore_rec_fits(&k_lang, 1u));
    CHECK(!ncore_rec_fits(&k_lang, 2u));
    CHECK(ncore_rec_fits(&k_shunt, 2u));
    CHECK(!ncore_rec_fits(&k_shunt, 1u));
    CHECK(!ncore_rec_fits(&k_shunt, 4u));
    CHECK(ncore_rec_fits(&k_panel, 7u));
    CHECK(!ncore_rec_fits(&k_panel, 6u));
    CHECK(ncore_rec_fits(&k_name, 17u));
    CHECK(ncore_rec_fits(&k_name, 1u));
    CHECK(!ncore_rec_fits(&k_name, 18u));
    CHECK(!ncore_rec_fits(&k_name, 0u));
}

TEST_CASE(a_wrong_size_never_reaches_the_backend)
{
    fake_t f = { .len = 0u };
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    uint8_t b[8] = { 0 };
    CHECK(!ncore_load(&s, &k_shunt, b, 1u));
    CHECK(!ncore_save(&s, &k_panel, b, 6u));
    CHECK(!ncore_load(&s, &k_lang, NULL, 1u));
    CHECK(!ncore_save(NULL, &k_lang, b, 1u));
    CHECK_EQ(f.calls, 0);
}

TEST_CASE(a_text_is_saved_to_its_nul_and_refused_past_its_size)
{
    fake_t f = { .len = 0u };
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    char name[17] = "RIG 2";
    CHECK(ncore_save(&s, &k_name, name, sizeof name));
    CHECK_EQ(f.last_n, 6u);                   /* "RIG 2" and its NUL */
    char back[17];
    memset(back, 'x', sizeof back);
    CHECK(ncore_load(&s, &k_name, back, sizeof back));
    CHECK(strcmp(back, "RIG 2") == 0);
    char over[18];
    memset(over, 'A', sizeof over);
    over[17] = '\0';                          /* 17 characters */
    CHECK(!ncore_save(&s, &k_name, over, sizeof over));
    char nonul[4] = { 'A', 'B', 'C', 'D' };
    CHECK(!ncore_save(&s, &k_name, nonul, sizeof nonul));
}

TEST_CASE(a_text_back_without_its_nul_is_refused_and_emptied)
{
    fake_t f = { .len = 4u };
    memcpy(f.val, "ABCD", 4u);
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    char back[4] = { 'z', 'z', 'z', 'z' };
    CHECK(!ncore_load(&s, &k_name, back, sizeof back));
    CHECK_EQ(back[0], '\0');
}

TEST_CASE(numbers_and_blobs_go_through_unchanged)
{
    fake_t f = { .len = 0u };
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    const uint16_t shunt = 9999u;
    uint16_t got = 0u;
    CHECK(ncore_save(&s, &k_shunt, &shunt, sizeof shunt));
    CHECK(ncore_load(&s, &k_shunt, &got, sizeof got));
    CHECK_EQ(got, 9999u);
    const uint8_t panel[7] = { 1u, 0x10u, 0x3Au, 0x5Cu, 0x7Eu, 0x90u, 0xC4u };
    uint8_t pb[7] = { 0 };
    CHECK(ncore_save(&s, &k_panel, panel, sizeof panel));
    CHECK(ncore_load(&s, &k_panel, pb, sizeof pb));
    CHECK(memcmp(pb, panel, sizeof pb) == 0);
    CHECK(ncore_erase(&s, &k_panel));
    CHECK(!ncore_load(&s, &k_panel, pb, sizeof pb));
}

TEST_CASE(a_backend_failure_is_a_failure)
{
    fake_t f = { .len = 1u, .fail = true };
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    uint8_t v = 1u;
    CHECK(!ncore_load(&s, &k_lang, &v, 1u));
    CHECK(!ncore_save(&s, &k_lang, &v, 1u));
    CHECK(!ncore_erase(&s, &k_lang));
    const ncore_store_t none = { NULL, NULL, NULL, &f };
    CHECK(!ncore_load(&none, &k_lang, &v, 1u));
    CHECK(!ncore_save(&none, &k_lang, &v, 1u));
    CHECK(!ncore_erase(&none, &k_lang));
}

TEST_CASE(a_record_never_stored_is_told_from_one_that_cannot_be_read)
{
    fake_t f = { .len = 0u };
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    uint8_t v = 9u;
    CHECK_EQ(ncore_lookup(&s, &k_lang, &v, 1u), NCORE_READ_NONE);
    fake_t bad = { .len = 0u, .fail = true };
    const ncore_store_t sb = { fake_get, fake_set, fake_erase, &bad };
    CHECK_EQ(ncore_lookup(&sb, &k_lang, &v, 1u), NCORE_READ_ERROR);
    CHECK_EQ(v, 9u);
    v = 1u;
    CHECK(ncore_save(&s, &k_lang, &v, 1u));
    CHECK_EQ(ncore_lookup(&s, &k_lang, &v, 1u), NCORE_READ_OK);
    CHECK_EQ(ncore_lookup(&s, &k_shunt, &v, 1u), NCORE_READ_ERROR);
    CHECK_EQ(ncore_lookup(NULL, &k_lang, &v, 1u), NCORE_READ_ERROR);
    f.len = 4u;
    memcpy(f.val, "ABCD", 4u);
    char back[4];
    CHECK_EQ(ncore_lookup(&s, &k_name, back, sizeof back), NCORE_READ_ERROR);
}

TEST_CASE(a_mark_tells_a_lost_value_from_one_never_stored)
{
    static const ncore_rec_t mark = { "kept", "lang", NCORE_REC_U8, 0u };
    uint8_t v = 5u;
    sf_reset();
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_NONE);
    CHECK_EQ(g_sf.changes, 0u);
    CHECK(ncore_kept_save(&k_sf, &k_lang, &mark, &v, 1u));
    CHECK_EQ(g_sf.changes, 2u);
    v = 6u;
    CHECK(ncore_kept_save(&k_sf, &k_lang, &mark, &v, 1u));
    CHECK_EQ(g_sf.changes, 3u);          /* the mark stands: not written again */
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_OK);
    CHECK_EQ(v, 6u);
    /* The mark lost: the value holds, and is marked again. */
    sf("kept", "lang")->got = NCORE_READ_NONE;
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_OK);
    CHECK_EQ(sf("kept", "lang")->got, NCORE_READ_OK);
    /* The value lost, or not readable. */
    sf("node", "lang")->got = NCORE_READ_NONE;
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_ERROR);
    sf("node", "lang")->got = NCORE_READ_ERROR;
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_ERROR);
    /* A mark that is not erased keeps the value. */
    sf("node", "lang")->got = NCORE_READ_OK;
    g_sf.power = 0u;
    CHECK(!ncore_kept_erase(&k_sf, &k_lang, &mark));
    CHECK_EQ(sf("node", "lang")->got, NCORE_READ_OK);
    g_sf.power = 9u;
    CHECK(ncore_kept_erase(&k_sf, &k_lang, &mark));
    CHECK_EQ(ncore_kept_lookup(&k_sf, &k_lang, &mark, &v, 1u), NCORE_READ_NONE);
    CHECK_EQ(ncore_kept_lookup(NULL, &k_lang, &mark, &v, 1u), NCORE_READ_ERROR);
}

int main(void)
{
    RUN(a_mark_tells_a_lost_value_from_one_never_stored);
    RUN(a_record_needs_names_nvs_takes_and_a_size);
    RUN(each_kind_takes_its_own_size_only);
    RUN(a_wrong_size_never_reaches_the_backend);
    RUN(a_text_is_saved_to_its_nul_and_refused_past_its_size);
    RUN(a_text_back_without_its_nul_is_refused_and_emptied);
    RUN(numbers_and_blobs_go_through_unchanged);
    RUN(a_backend_failure_is_a_failure);
    RUN(a_record_never_stored_is_told_from_one_that_cannot_be_read);
    return test_summary("ncore_store");
}
