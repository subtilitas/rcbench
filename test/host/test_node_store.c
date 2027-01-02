/**
 * @file
 * @brief The node's own settings and their store
 *         (firmware/node/main/common/node_store.c), over a store in memory.
 *
 * The failures this is about: a stored name or address out of range taken
 * as it is, a shunt changed on the node's SETUP that a later link reads as
 * the agreed one (so a panel's older value would overwrite it), a panel's
 * SHUNT that leaves the node's change pending, a value stored on a
 * balance node that has no shunt, and an age that wraps.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "node_store.h"
#include "rcnode.h"

/** @brief The fake store: one value per key and the writes counted. */
typedef struct {
    uint8_t  val[NST_K_COUNT][RCNODE_UNAME_MAX + 1u];
    size_t   len[NST_K_COUNT];
    bool     have[NST_K_COUNT];
    bool     broken[NST_K_COUNT]; /**< its read fails */
    unsigned writes;
    bool     fail;
} fake_t;

/** @brief nst_io_t's load over the fake. */
static ncore_read_t f_load(void *ctx, nst_key_t k, void *buf, size_t n)
{
    const fake_t *f = ctx;
    if (!f->have[k] && !f->broken[k]) {
        return NCORE_READ_NONE;
    }
    if (f->len[k] > n) {
        return NCORE_READ_ERROR;
    }
    memcpy(buf, f->val[k], f->len[k]);   /* with an error too: not to be used */
    return f->broken[k] ? NCORE_READ_ERROR : NCORE_READ_OK;
}

/** @brief nst_io_t's save over the fake. */
static bool f_save(void *ctx, nst_key_t k, const void *buf, size_t n)
{
    fake_t *f = ctx;
    ++f->writes;
    if (f->fail || n > sizeof f->val[k]) {
        return false;
    }
    memcpy(f->val[k], buf, n);
    f->len[k] = n;
    f->have[k] = true;
    return true;
}

/** @brief Put a value into the fake directly. */
static void put(fake_t *f, nst_key_t k, const void *v, size_t n)
{
    memcpy(f->val[k], v, n);
    f->len[k] = n;
    f->have[k] = true;
}

TEST_CASE(an_empty_store_reads_as_every_default)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_STR_EQ(s.v.name, "");
    CHECK_EQ(s.v.i228, RCNODE_I228_AUTO);
    CHECK_EQ(s.v.shunt, RCNODE_SHUNT_DEF_UOHM);
    CHECK_EQ(s.agreed, RCNODE_SHUNT_DEF_UOHM);
    CHECK_EQ(s.lang, RCNODE_LANG_EN);
    CHECK_EQ(s.v.factor, RCNODE_FACTOR_ONE);
    CHECK(!s.v.reversed);
    CHECK_EQ(nst_unread(&s.v), 0u);
    nst_load(&s, NULL, true);
    CHECK_EQ(s.v.shunt, RCNODE_SHUNT_DEF_UOHM);
    CHECK_EQ(s.v.factor, RCNODE_FACTOR_ONE);
}

TEST_CASE(a_bad_stored_name_reads_as_the_default_a_bad_address_or_shunt_as_none)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    put(&f, NST_K_NAME, "lower", 6);
    const uint8_t a = 0x38u;
    put(&f, NST_K_I228, &a, 1);
    const uint16_t sh = 20000u;
    put(&f, NST_K_SHUNT, &sh, 2);
    const uint8_t lang = 7u;
    put(&f, NST_K_LANG, &lang, 1);
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_STR_EQ(s.v.name, "");
    CHECK_EQ(s.v.i228, NST_I228_UNREAD);
    CHECK_EQ(s.v.shunt, NST_SHUNT_UNREAD);
    CHECK_EQ(nst_unread(&s.v), NST_CH_SHUNT | NST_CH_I228);
    CHECK_EQ(s.lang, RCNODE_LANG_EN);
    /* A name of 17 bytes without its NUL is cut and refused as too long
     * only when it breaks the rule; 16 good characters stand. */
    put(&f, NST_K_NAME, "0123456789ABCDEF", 17);
    const uint8_t b = 0x4Fu;
    put(&f, NST_K_I228, &b, 1);
    nst_load(&s, &io, true);
    CHECK_STR_EQ(s.v.name, "0123456789ABCDEF");
    CHECK_EQ(s.v.i228, 0x4Fu);
}

TEST_CASE(a_stored_shunt_from_before_agreed_counts_as_agreed)
{
    /* A node updated from the release with SHUNT alone has no agreed
     * value: its shunt is the agreed one, as the panel last wrote it. */
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    const uint16_t sh = 500u;
    put(&f, NST_K_SHUNT, &sh, 2);
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.shunt, 500u);
    CHECK_EQ(s.agreed, 500u);
    rcnode_config_t c;
    nst_config(&s, 1000u, &c);
    CHECK_EQ(c.shunt_age_s, RCNODE_AGE_NONE);
    CHECK_EQ(rcnode_shunt_sync(500u, c.shunt_uohm, c.shunt_agreed,
                               c.shunt_age_s, 0u), RCNODE_SYNC_KEEP);
}

TEST_CASE(setup_save_stores_what_changed_and_starts_the_shunt_clock)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    nst_vals_t v = s.v;
    strcpy(v.name, "XT90 MAIN");
    v.i228 = 0x45u;
    v.shunt = 500u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 5000u),
             NST_CH_NAME | NST_CH_I228 | NST_CH_SHUNT);
    CHECK_EQ(f.writes, 4u);
    CHECK_EQ(s.agreed, RCNODE_SHUNT_DEF_UOHM);
    rcnode_config_t c;
    nst_config(&s, 12999u, &c);
    CHECK_EQ(c.flags, RCNODE_CF_SHUNT | RCNODE_CF_RANGE);   /* AUTO */
    CHECK_EQ(c.shunt_uohm, 500u);
    CHECK_EQ(c.shunt_agreed, RCNODE_SHUNT_DEF_UOHM);
    CHECK_EQ(c.shunt_age_s, 7u);
    CHECK_EQ(c.i228_set, 0x45u);
    CHECK_STR_EQ(c.name, "XT90 MAIN");
    /* Saved again unchanged: nothing written. */
    CHECK_EQ(nst_setup_save(&s, &io, &v, 6000u), 0u);
    CHECK_EQ(f.writes, 4u);
    /* A restart reads the same values back. */
    nst_t r;
    nst_load(&r, &io, true);
    CHECK_STR_EQ(r.v.name, "XT90 MAIN");
    CHECK_EQ(r.v.i228, 0x45u);
    CHECK_EQ(r.v.shunt, 500u);
    CHECK_EQ(r.agreed, RCNODE_SHUNT_DEF_UOHM);
    /* After the restart the change is still the node's, of unknown age. */
    nst_config(&r, 0u, &c);
    CHECK_EQ(c.shunt_age_s, RCNODE_AGE_NONE);
    CHECK_EQ(rcnode_shunt_sync(RCNODE_SHUNT_DEF_UOHM, c.shunt_uohm,
                               c.shunt_agreed, c.shunt_age_s, 0u),
             RCNODE_SYNC_ADOPT);
}

TEST_CASE(setup_save_refuses_a_value_out_of_range)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    nst_vals_t v = s.v;
    v.shunt = 49u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    v.shunt = 10001u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    v.shunt = 200u;
    v.i228 = 0x50u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    v.i228 = 0u;
    strcpy(v.name, " A");
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    CHECK_EQ(f.writes, 0u);
}

TEST_CASE(a_panel_shunt_sets_the_agreed_value_and_stops_the_clock)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    nst_vals_t v = s.v;
    v.shunt = 500u;
    (void)nst_setup_save(&s, &io, &v, 0u);
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SHUNT;
    c.shunt_uohm = 500u;          /* the panel took the node's value */
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_AGREE);
    rcnode_config_t g;
    nst_config(&s, 4000u, &g);
    CHECK_EQ(g.shunt_agreed, 500u);
    CHECK_EQ(g.shunt_age_s, RCNODE_AGE_NONE);
    c.shunt_uohm = 1000u;         /* the panel's own change */
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_SHUNT | NST_CH_AGREE);
    CHECK_EQ(s.v.shunt, 1000u);
    CHECK_EQ(s.agreed, 1000u);
    c.shunt_uohm = 20u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_EQ(s.v.shunt, 1000u);
}

TEST_CASE(a_panel_name_and_address_write_and_their_refusals)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_NAME;
    strcpy(c.name, "BENCH 2");
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_NAME);
    CHECK_STR_EQ(s.v.name, "BENCH 2");
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    strcpy(c.name, "bad");
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_STR_EQ(s.v.name, "BENCH 2");
    c.op = RCNODE_OP_I228;
    c.i228 = 0x41u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_I228);
    c.i228 = 0x77u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_EQ(s.v.i228, 0x41u);
    c.op = RCNODE_OP_RUN;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
}

TEST_CASE(a_balance_node_keeps_a_name_and_no_shunt)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    const uint16_t sh = 500u;
    put(&f, NST_K_SHUNT, &sh, 2);
    nst_t s;
    nst_load(&s, &io, false);
    CHECK_EQ(s.v.shunt, RCNODE_SHUNT_DEF_UOHM);
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SHUNT;
    c.shunt_uohm = 700u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    c.op = RCNODE_OP_I228;
    c.i228 = 0x40u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    c.op = RCNODE_OP_NAME;
    strcpy(c.name, "PROP 1");
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_NAME);
    rcnode_config_t g;
    nst_config(&s, 0u, &g);
    CHECK_EQ(g.flags, 0u);
    CHECK_EQ(g.shunt_uohm, 0u);
    CHECK_EQ(g.i228_set, 0u);
    CHECK_STR_EQ(g.name, "PROP 1");
}

TEST_CASE(the_age_saturates_and_survives_the_clock_wrap)
{
    nst_t s;
    nst_load(&s, NULL, true);
    nst_vals_t v = s.v;
    v.shunt = 300u;
    (void)nst_setup_save(&s, NULL, &v, 0xFFFFF000u);
    rcnode_config_t g;
    nst_config(&s, 0x00001000u, &g);   /* 8192ms later, past the wrap */
    CHECK_EQ(g.shunt_age_s, 8u);
    nst_config(&s, 0xFFFFF000u + 70000000u, &g);
    CHECK_EQ(g.shunt_age_s, RCNODE_AGE_NONE - 1u);
    CHECK(s.failed > 0u);              /* no store: each write counted */
}

TEST_CASE(the_last_panel_language_is_kept)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    CHECK(nst_lang(&s, &io, RCNODE_LANG_DE));
    CHECK(!nst_lang(&s, &io, RCNODE_LANG_DE));
    nst_t r;
    nst_load(&r, &io, true);
    CHECK_EQ(r.lang, RCNODE_LANG_DE);
    CHECK(nst_lang(&r, &io, 9u));
    CHECK_EQ(r.lang, RCNODE_LANG_EN);
}

TEST_CASE(config_goes_out_only_after_the_central_asked_on_the_link)
{
    /* An older panel writes SHUNT and never CONFIG: no packet it does not
     * know reaches it.  A newer one asks; the link's end stops it. */
    nst_t s;
    nst_load(&s, NULL, true);
    CHECK(!nst_sends_config(&s));
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SHUNT;
    c.shunt_uohm = 500u;
    CHECK(nst_panel_op(&s, NULL, &c) != 0u);
    CHECK(!nst_sends_config(&s));
    nst_ask(&s, true);
    CHECK(nst_sends_config(&s));
    nst_ask(&s, false);
    CHECK(!nst_sends_config(&s));
    /* INFO keeps its 20 bytes: an older panel reads it as before. */
    CHECK_EQ(RCNODE_INFO_LEN, 20u);
}

TEST_CASE(config_counts_its_own_seq_not_streams)
{
    /* Each CONFIG takes the next of its own count: no STREAM seq is
     * taken, so the meter's count of lost packets on the central does not
     * move by a CONFIG between two windows. */
    nst_t s;
    nst_load(&s, NULL, true);
    rcnode_config_t a;
    rcnode_config_t b;
    nst_config(&s, 0u, &a);
    nst_config(&s, 0u, &b);
    CHECK_EQ((unsigned)(uint8_t)(b.hdr.seq - a.hdr.seq), 1u);
    for (unsigned k = 0u; k < 255u; ++k) {
        nst_config(&s, 0u, &b);
    }
    CHECK_EQ(b.hdr.seq, a.hdr.seq);       /* wraps at 256 */
}

/* RANGE: AUTO from an empty store, a panel write stored and kept over a
 * restart, an unknown stored value AUTO, CONFIG's flags carrying it. */
TEST_CASE(the_range_choice_is_stored_kept_over_a_restart_and_unknown_is_auto)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.range, RCNODE_RANGE_AUTO);
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_RANGE;
    c.range = RCNODE_RANGE_FINE;
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_RANGE);
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);       /* the same: nothing */
    c.range = 3u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_EQ(s.v.range, RCNODE_RANGE_FINE);
    rcnode_config_t g;
    nst_config(&s, 0u, &g);
    CHECK_EQ(g.flags, RCNODE_CF_SHUNT | RCNODE_CF_RANGE
                      | (RCNODE_RANGE_FINE << RCNODE_CF_RANGE_SHIFT));
    CHECK_EQ(rcnode_cfg_range(&g), RCNODE_RANGE_FINE);
    /* The restart: the store reads FINE back. */
    nst_t again;
    nst_load(&again, &io, true);
    CHECK_EQ(again.v.range, RCNODE_RANGE_FINE);
    c.range = RCNODE_RANGE_COARSE;
    CHECK_EQ(nst_panel_op(&again, &io, &c), NST_CH_RANGE);
    nst_load(&again, &io, true);
    CHECK_EQ(again.v.range, RCNODE_RANGE_COARSE);
    /* A stored value no choice has reads as AUTO. */
    const uint8_t bad = 7u;
    put(&f, NST_K_RANGE, &bad, 1);
    nst_load(&again, &io, true);
    CHECK_EQ(again.v.range, RCNODE_RANGE_AUTO);
    /* A role without a shunt keeps none. */
    nst_t bal;
    nst_load(&bal, &io, false);
    c.range = RCNODE_RANGE_FINE;
    CHECK_EQ(nst_panel_op(&bal, &io, &c), 0u);
    nst_config(&bal, 0u, &g);
    CHECK_EQ(g.flags, 0u);
}

/* The node's own SETUP writes the range choice under the panel's key: SAVE
 * stores a changed choice (NST_CH_RANGE), keeps it over a restart and puts
 * it in CONFIG's flags; a choice no range has is refused with nothing
 * stored; a role without a shunt keeps AUTO and stores none. */
TEST_CASE(setup_save_stores_the_range_choice_under_the_panels_key)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    nst_vals_t v = s.v;
    v.range = RCNODE_RANGE_COARSE;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), NST_CH_RANGE);
    CHECK(f.have[NST_K_RANGE] && f.val[NST_K_RANGE][0] == RCNODE_RANGE_COARSE);
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    rcnode_config_t g;
    nst_config(&s, 0u, &g);
    CHECK_EQ(rcnode_cfg_range(&g), RCNODE_RANGE_COARSE);
    nst_t again;
    nst_load(&again, &io, true);
    CHECK_EQ(again.v.range, RCNODE_RANGE_COARSE);
    /* A panel's RANGE and the SETUP's SAVE share the value. */
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_RANGE;
    c.range = RCNODE_RANGE_FINE;
    CHECK_EQ(nst_panel_op(&again, &io, &c), NST_CH_RANGE);
    CHECK_EQ(again.v.range, RCNODE_RANGE_FINE);
    /* Out of range: refused, nothing stored. */
    const unsigned w = f.writes;
    v = again.v;
    v.range = 3u;
    CHECK_EQ(nst_setup_save(&again, &io, &v, 0u), 0u);
    CHECK_EQ(f.writes, w);
    CHECK_EQ(again.v.range, RCNODE_RANGE_FINE);
    /* No shunt: the choice stays AUTO and is not stored. */
    fake_t fb;
    memset(&fb, 0, sizeof fb);
    const nst_io_t iob = { f_load, f_save, &fb };
    nst_t bal;
    nst_load(&bal, &iob, false);
    v = bal.v;
    v.range = RCNODE_RANGE_COARSE;
    CHECK_EQ(nst_setup_save(&bal, &iob, &v, 0u), 0u);
    CHECK_EQ(bal.v.range, RCNODE_RANGE_AUTO);
    CHECK(!fb.have[NST_K_RANGE]);
}

TEST_CASE(screen_and_light_default_store_and_read_out_of_range_as_default)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.screen, NST_SCREEN_VALUES);
    CHECK_EQ(s.v.light, NST_LIGHT_OFF);
    /* SETUP's SAVE stores each, on every role. */
    nst_vals_t v = s.v;
    v.screen = NST_SCREEN_GRAPH;
    v.light = NST_LIGHT_TEMP;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), NST_CH_SCREEN | NST_CH_LIGHT);
    CHECK(f.have[NST_K_SCREEN] && f.val[NST_K_SCREEN][0] == NST_SCREEN_GRAPH);
    CHECK(f.have[NST_K_LIGHT] && f.val[NST_K_LIGHT][0] == NST_LIGHT_TEMP);
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.screen, NST_SCREEN_GRAPH);
    CHECK_EQ(s.v.light, NST_LIGHT_TEMP);
    nst_load(&s, &io, false);
    CHECK_EQ(s.v.screen, NST_SCREEN_GRAPH);
    v = s.v;
    v.light = NST_LIGHT_POWER;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), NST_CH_LIGHT);
    /* A stored byte out of range reads as the default. */
    const uint8_t bad_screen = NST_SCREEN_N;
    const uint8_t bad_light = NST_LIGHT_N;
    put(&f, NST_K_SCREEN, &bad_screen, 1);
    put(&f, NST_K_LIGHT, &bad_light, 1);
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.screen, NST_SCREEN_VALUES);
    CHECK_EQ(s.v.light, NST_LIGHT_OFF);
    /* SAVE refuses a value out of range and stores nothing. */
    v = s.v;
    v.screen = NST_SCREEN_N;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    v = s.v;
    v.light = 0xFFu;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 0u), 0u);
    CHECK_EQ(s.v.light, NST_LIGHT_OFF);
}

/* The default shunt under a node with another one shows every current wrong
 * by their ratio, and AUTO may find another part: neither is taken for a value
 * that cannot be read, and each stays unread until it is written. */
/* NVS drops a damaged record and answers that none is stored.  The default
 * with the agreed value beside it is a change of the node's own to a panel,
 * which takes 200uOhm into NODE SHUNT: half the current on 100uOhm. */
TEST_CASE(a_shunt_lost_beside_its_agreed_value_is_not_the_default)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    const rcnode_ctl_t w = { .op = RCNODE_OP_SHUNT, .shunt_uohm = 100u };
    (void)nst_panel_op(&s, &io, &w);
    for (int bad = 0; bad < 3; ++bad) {
        f.have[NST_K_SHUNT] = false;
        f.broken[NST_K_AGREED] = bad == 1;
        if (bad == 2) {
            const uint16_t out = 7u;     /* out of range: something was stored */
            put(&f, NST_K_AGREED, &out, 2);
        }
        nst_load(&s, &io, true);
        CHECK_EQ(nst_unread(&s.v), NST_CH_SHUNT);
        rcnode_config_t c;
        nst_config(&s, 1000u, &c);
        CHECK_EQ(rcnode_shunt_sync(100u, c.shunt_uohm, c.shunt_agreed,
                                   c.shunt_age_s, UINT32_MAX),
                 RCNODE_SYNC_WRITE);
    }
    /* The panel's write ends it. */
    f.broken[NST_K_AGREED] = false;
    (void)nst_panel_op(&s, &io, &w);
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.shunt, 100u);
    CHECK_EQ(s.agreed, 100u);
    /* The agreed value lost: the shunt stands for it. */
    f.have[NST_K_AGREED] = false;
    nst_load(&s, &io, true);
    CHECK_EQ(s.v.shunt, 100u);
    CHECK_EQ(s.agreed, 100u);
}

/* The user gives the node its shunt again without a panel in reach: after a
 * restart that value holds against the panel's own. */
TEST_CASE(a_shunt_set_on_the_node_after_a_loss_wins_over_the_panels)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    const uint16_t was = 100u;
    put(&f, NST_K_SHUNT, &was, 2);
    put(&f, NST_K_AGREED, &was, 2);
    f.broken[NST_K_SHUNT] = true;
    nst_t s;
    nst_load(&s, &io, true);
    f.broken[NST_K_SHUNT] = false;
    nst_vals_t v = s.v;
    v.shunt = 100u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 1000u), NST_CH_SHUNT);
    static const struct {
        uint16_t      panel;
        rcnode_sync_t want;
    } k_case[] = {
        { 200u, RCNODE_SYNC_ADOPT },
        { 500u, RCNODE_SYNC_ADOPT },
        { 100u, RCNODE_SYNC_ACK },
    };
    for (int start = 0; start < 2; ++start) {
        rcnode_config_t c;
        nst_config(&s, 2000u, &c);
        CHECK_EQ(c.shunt_uohm, 100u);
        for (size_t i = 0u; i < sizeof k_case / sizeof k_case[0]; ++i) {
            CHECK_EQ(rcnode_shunt_sync(k_case[i].panel, c.shunt_uohm,
                                       c.shunt_agreed, c.shunt_age_s,
                                       UINT32_MAX), k_case[i].want);
        }
        nst_load(&s, &io, true);        /* a restart */
        CHECK_EQ(nst_unread(&s.v), 0u);
    }
}

TEST_CASE(a_shunt_or_address_that_cannot_be_read_stays_unread_until_written)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    const uint16_t sh = 500u;
    const uint8_t a = 0x45u;
    put(&f, NST_K_SHUNT, &sh, 2);
    put(&f, NST_K_AGREED, &sh, 2);
    put(&f, NST_K_I228, &a, 1);
    f.broken[NST_K_SHUNT] = true;
    f.broken[NST_K_I228] = true;
    nst_t s;
    nst_load(&s, &io, true);
    CHECK_EQ(nst_unread(&s.v), NST_CH_SHUNT | NST_CH_I228);
    /* CONFIG names no shunt: a panel writes its own, also when that is the
     * default, and never takes one from the node. */
    rcnode_config_t c;
    nst_config(&s, 1000u, &c);
    CHECK_EQ(c.shunt_uohm, 0u);
    CHECK_EQ(c.shunt_agreed, 0u);
    CHECK_EQ(c.i228_set, RCNODE_I228_AUTO);
    uint8_t b[RCNODE_PKT_MAX];
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN);
    static const uint16_t k_panel[] = { 50u, 200u, 500u, 10000u };
    for (size_t i = 0u; i < sizeof k_panel / sizeof k_panel[0]; ++i) {
        CHECK_EQ(rcnode_shunt_sync(k_panel[i], c.shunt_uohm, c.shunt_agreed,
                                   c.shunt_age_s, UINT32_MAX),
                 RCNODE_SYNC_WRITE);
    }
    /* The node's SETUP saved for another setting writes neither. */
    nst_vals_t v = s.v;
    strcpy(v.name, "PACK");
    f.writes = 0u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 1000u), NST_CH_NAME);
    CHECK_EQ(f.writes, 1u);
    CHECK_EQ(nst_unread(&s.v), NST_CH_SHUNT | NST_CH_I228);
    /* The panel's SHUNT, the default itself: stored, and known. */
    f.broken[NST_K_SHUNT] = false;
    const rcnode_ctl_t w = { .op = RCNODE_OP_SHUNT,
                             .shunt_uohm = RCNODE_SHUNT_DEF_UOHM };
    CHECK_EQ(nst_panel_op(&s, &io, &w), NST_CH_SHUNT | NST_CH_AGREE);
    CHECK_EQ(nst_unread(&s.v), NST_CH_I228);
    /* AUTO on the node's SETUP: a choice like any other. */
    f.broken[NST_K_I228] = false;
    v = s.v;
    v.i228 = RCNODE_I228_AUTO;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 2000u), NST_CH_I228);
    CHECK_EQ(nst_unread(&s.v), 0u);
    nst_load(&s, &io, true);
    CHECK_EQ(nst_unread(&s.v), 0u);
    CHECK_EQ(s.v.shunt, RCNODE_SHUNT_DEF_UOHM);
    /* An open SETUP that still holds "not readable" leaves the panel's write
     * alone; a role without a shunt has nothing to read. */
    v.shunt = NST_SHUNT_UNREAD;
    v.i228 = NST_I228_UNREAD;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 3000u), 0u);
    CHECK_EQ(s.v.shunt, RCNODE_SHUNT_DEF_UOHM);
    f.broken[NST_K_SHUNT] = true;
    nst_load(&s, &io, false);
    CHECK_EQ(nst_unread(&s.v), 0u);
}

/* FRONT from a panel: the factor and the direction in one record, kept over a
 * restart; a read changes nothing; a value again is no change. */
TEST_CASE(a_panels_front_is_stored_in_one_record_and_kept)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_FRONT;                          /* a read */
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_EQ(f.writes, 0u);
    c.factor = 4030u;
    c.front_flags = RCNODE_FF_REVERSED;
    CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_FRONT);
    CHECK_EQ(f.writes, 1u);
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    CHECK_EQ(f.writes, 1u);
    nst_t again;
    nst_load(&again, &io, true);
    CHECK_EQ(again.v.factor, 4030u);
    CHECK(again.v.reversed);
    c.front_flags = 0u;                     /* the direction alone */
    CHECK_EQ(nst_panel_op(&again, &io, &c), NST_CH_FRONT);
    nst_load(&again, &io, true);
    CHECK(!again.v.reversed);
    c.factor = 999u;
    CHECK_EQ(nst_panel_op(&again, &io, &c), 0u);
    CHECK_EQ(again.v.factor, 4030u);
    /* A role without an INA228 keeps none. */
    nst_load(&s, &io, false);
    c.factor = 2000u;
    CHECK_EQ(nst_panel_op(&s, &io, &c), 0u);
    nst_front_ask(&s);
    rcnode_pwr_front_t p;
    CHECK(!nst_front(&s, &p));
}

/* The node's own SETUP: stored when it differs, refused out of range with
 * nothing else taken, and unreadable values left alone. */
TEST_CASE(setup_saves_the_front_and_refuses_one_out_of_range)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const nst_io_t io = { f_load, f_save, &f };
    nst_t s;
    nst_load(&s, &io, true);
    nst_vals_t v = s.v;
    v.shunt = 500u;
    v.factor = 4030u;
    v.reversed = true;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 1000u), NST_CH_SHUNT | NST_CH_FRONT);
    v.factor = 10001u;
    v.shunt = 200u;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 1000u), 0u);
    CHECK_EQ(s.v.shunt, 500u);
    v = s.v;
    v.factor = NST_FACTOR_UNREAD;
    v.reversed = false;
    CHECK_EQ(nst_setup_save(&s, &io, &v, 1000u), 0u);
    CHECK_EQ(s.v.factor, 4030u);
    CHECK(s.v.reversed);
}

/* A record that is damaged or out of range is no factor: every voltage would
 * be wrong by it, so it is named as not readable until one is written. */
TEST_CASE(a_front_that_cannot_be_read_waits_for_a_write)
{
    static const uint16_t k_bad[] = { 0u, 999u, 10001u, 0x8000u, 0x7FFFu,
                                      0xFFFFu };
    fake_t f;
    nst_t s;
    for (size_t i = 0u; i <= sizeof k_bad / sizeof k_bad[0]; ++i) {
        memset(&f, 0, sizeof f);
        const nst_io_t io = { f_load, f_save, &f };
        const uint16_t w = i < sizeof k_bad / sizeof k_bad[0] ? k_bad[i] : 4030u;
        put(&f, NST_K_FRONT, &w, sizeof w);
        f.broken[NST_K_FRONT] = w == 4030u;
        nst_load(&s, &io, true);
        CHECK_EQ(s.v.factor, NST_FACTOR_UNREAD);
        CHECK_EQ(nst_unread(&s.v), NST_CH_FRONT);
        nst_front_ask(&s);
        rcnode_pwr_front_t p;
        CHECK(nst_front(&s, &p));
        CHECK_EQ(p.factor, RCNODE_FACTOR_NONE);
        const rcnode_ctl_t c = { .op = RCNODE_OP_FRONT,
                                 .factor = RCNODE_FACTOR_ONE };
        CHECK_EQ(nst_panel_op(&s, &io, &c), NST_CH_FRONT);
        CHECK_EQ(nst_unread(&s.v), 0u);
    }
}

/* RCNODE_T_PWR_FRONT goes out from the FRONT write to the link's end, with a
 * count of its own. */
TEST_CASE(the_front_packet_goes_only_to_a_central_that_asked)
{
    nst_t s;
    nst_load(&s, NULL, true);
    rcnode_pwr_front_t p;
    CHECK(!nst_front(&s, &p));
    nst_ask(&s, true);                     /* CONFIG asks no FRONT */
    CHECK(!nst_front(&s, &p));
    nst_front_ask(&s);
    CHECK(nst_front(&s, &p));
    CHECK_EQ(p.hdr.seq, 0u);
    CHECK_EQ(p.factor, RCNODE_FACTOR_ONE);
    CHECK_EQ(p.flags, 0u);
    s.v.reversed = true;
    CHECK(nst_front(&s, &p));
    CHECK_EQ(p.hdr.seq, 1u);
    CHECK_EQ(p.flags, RCNODE_FF_REVERSED);
    CHECK(!nst_front(&s, NULL));
    nst_ask(&s, true);                     /* CONFIG again: still asked */
    CHECK(nst_front(&s, &p));
    nst_ask(&s, false);                    /* the link's end */
    CHECK(!nst_front(&s, &p));
    nst_front_ask(NULL);
    CHECK(!nst_front(NULL, &p));
}

int main(void)
{
    RUN(an_empty_store_reads_as_every_default);
    RUN(a_bad_stored_name_reads_as_the_default_a_bad_address_or_shunt_as_none);
    RUN(a_stored_shunt_from_before_agreed_counts_as_agreed);
    RUN(setup_save_stores_what_changed_and_starts_the_shunt_clock);
    RUN(setup_save_refuses_a_value_out_of_range);
    RUN(a_panel_shunt_sets_the_agreed_value_and_stops_the_clock);
    RUN(a_panel_name_and_address_write_and_their_refusals);
    RUN(a_balance_node_keeps_a_name_and_no_shunt);
    RUN(the_age_saturates_and_survives_the_clock_wrap);
    RUN(the_last_panel_language_is_kept);
    RUN(config_goes_out_only_after_the_central_asked_on_the_link);
    RUN(config_counts_its_own_seq_not_streams);
    RUN(the_range_choice_is_stored_kept_over_a_restart_and_unknown_is_auto);
    RUN(screen_and_light_default_store_and_read_out_of_range_as_default);
    RUN(setup_save_stores_the_range_choice_under_the_panels_key);
    RUN(a_shunt_lost_beside_its_agreed_value_is_not_the_default);
    RUN(a_shunt_set_on_the_node_after_a_loss_wins_over_the_panels);
    RUN(a_shunt_or_address_that_cannot_be_read_stays_unread_until_written);
    RUN(a_panels_front_is_stored_in_one_record_and_kept);
    RUN(setup_saves_the_front_and_refuses_one_out_of_range);
    RUN(a_front_that_cannot_be_read_waits_for_a_write);
    RUN(the_front_packet_goes_only_to_a_central_that_asked);
    return test_summary("node_store");
}
