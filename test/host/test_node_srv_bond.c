/**
 * @file
 * @brief The servo node's bond rules and pairing window
 *         (firmware/node/main/servo_ble/node_srv_bond.c).
 *
 * The failures this is about: a throttle, a servo command, a set point or
 * a tunnel write taken from a central without a bond; STOP or an OFF
 * refused to any central; the phone app's writes refused while APP MODE
 * is on; a pairing taken outside the window the node's screen opened; a
 * Just Works or short-key link kept as a bond; a window or comparison
 * that outlives its 30s; a bonded central that reconnects and is not
 * asked to encrypt, or an unbonded one asked to pair; a bonded central
 * that lost its key and so deletes the node's keys outside the window; an
 * APP MODE switched off that reads as ON when the store cannot be read, or
 * whose failed write nobody sees or nobody repeats; a repeated write that
 * switches the mode, wears the flash, or runs into an output that is on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_srv_bond.h"
#include "store_fake.h"
#include "rcnode.h"

#include <stddef.h>

/** @brief A bonded link's security. */
static const nbd_sec_t k_bond = { true, true, true, 16u };

/** @brief The phone app's writes (RCBenchAndroid scripts/node/srv_drive.gd)
 *         with SRV_POWER's on byte. */
static const uint8_t k_app_ops[][2] = {
    { RCNODE_OP_SRV_KA, 0u },    { RCNODE_OP_SRV_STOP, 0u },
    { RCNODE_OP_SRV_SAFE, 0u },  { RCNODE_OP_SRV_ARM, 0u },
    { RCNODE_OP_SRV_POWER, 1u }, { RCNODE_OP_SRV_POWER, 0u },
    { RCNODE_OP_SRV_PWREP, 0u }, { RCNODE_OP_LANG, 0u },
    { RCNODE_OP_SRV_SETMV, 0u }, { RCNODE_OP_SRV_TRIP, 0u },
    { RCNODE_OP_SRV_TRIP, RCNODE_TRIP_REPORT },
};

/** @brief The panel's own writes, which need a bond. */
static const uint8_t k_panel_ops[] = {
    RCNODE_OP_SRV_ACCEPT, RCNODE_OP_SRV_SOURCE,
    RCNODE_OP_SRV_CMD,    RCNODE_OP_SRV_TUN,   RCNODE_OP_SRV_THR,
    RCNODE_OP_SRV_SUB,    RCNODE_OP_SRV_STALL, RCNODE_OP_SRV_RUN,
    RCNODE_OP_SRV_GRANT,  RCNODE_OP_SRV_WHO,
};

/** @brief The writes that only switch off or read: every central. */
static const uint8_t k_always_ops[] = {
    RCNODE_OP_SRV_KA,    RCNODE_OP_SRV_KAT,    RCNODE_OP_SRV_STOP,
    RCNODE_OP_SRV_SAFE,  RCNODE_OP_SRV_PWREP,  RCNODE_OP_SRV_WINREP,
    RCNODE_OP_LANG,
};

TEST_CASE(an_unbonded_app_does_its_writes_with_app_mode_on)
{
    for (size_t i = 0; i < sizeof(k_app_ops) / sizeof(k_app_ops[0]); ++i) {
        CHECK(nbd_allows(k_app_ops[i][0], k_app_ops[i][1], false, true));
    }
}

TEST_CASE(an_unbonded_central_never_sends_the_panels_writes)
{
    for (size_t i = 0; i < sizeof(k_panel_ops); ++i) {
        /* arg: SRV_SOURCE's PASS; every other op ignores it. */
        CHECK_EQ(NBD_PANEL, nbd_class(k_panel_ops[i], RCNODE_SSRC_PASS));
        CHECK(!nbd_allows(k_panel_ops[i], RCNODE_SSRC_PASS, false, true));
        CHECK(!nbd_allows(k_panel_ops[i], RCNODE_SSRC_BENCH, false, false));
        CHECK(nbd_allows(k_panel_ops[i], RCNODE_SSRC_PASS, true, false));
    }
}

TEST_CASE(stop_and_the_offs_pass_from_every_central)
{
    for (size_t i = 0; i < sizeof(k_always_ops); ++i) {
        CHECK_EQ(NBD_ALWAYS, nbd_class(k_always_ops[i], 0u));
        CHECK(nbd_allows(k_always_ops[i], 0u, false, false));
    }
    CHECK(nbd_allows(RCNODE_OP_SRV_POWER, 0u, false, false));
    CHECK(!nbd_allows(RCNODE_OP_SRV_POWER, 1u, false, false));
    /* SOURCE OFF drives the output low: every central. */
    CHECK(nbd_allows(RCNODE_OP_SRV_SOURCE, RCNODE_SSRC_OFF, false, false));
    CHECK(!nbd_allows(RCNODE_OP_SRV_SOURCE, RCNODE_SSRC_BENCH, false, true));
}

TEST_CASE(app_mode_off_leaves_reading_and_switching_off)
{
    CHECK(!nbd_allows(RCNODE_OP_SRV_ARM, 0u, false, false));
    CHECK(!nbd_allows(RCNODE_OP_SRV_PEAKS, 0u, false, false));
    CHECK(nbd_allows(RCNODE_OP_SRV_ARM, 0u, true, false));
    CHECK(nbd_allows(RCNODE_OP_SRV_PEAKS, 0u, true, false));
    /* SETMV as ARM: the app's rail voltage with APP MODE on or a bond. */
    CHECK_EQ(NBD_APP, nbd_class(RCNODE_OP_SRV_SETMV, 0u));
    CHECK(nbd_allows(RCNODE_OP_SRV_SETMV, 0u, false, true));
    CHECK(!nbd_allows(RCNODE_OP_SRV_SETMV, 0u, false, false));
    CHECK(nbd_allows(RCNODE_OP_SRV_SETMV, 0u, true, false));
    CHECK(nbd_allows(RCNODE_OP_SRV_SETMV, 1u, true, true));
    /* TRIP's write on every channel as SETMV; its report from every
     * central. */
    for (uint8_t ch = 0u; ch < RCNODE_SRV_CH; ++ch) {
        CHECK_EQ(NBD_APP, nbd_class(RCNODE_OP_SRV_TRIP, ch));
        CHECK(nbd_allows(RCNODE_OP_SRV_TRIP, ch, false, true));
        CHECK(!nbd_allows(RCNODE_OP_SRV_TRIP, ch, false, false));
        CHECK(nbd_allows(RCNODE_OP_SRV_TRIP, ch, true, false));
    }
    CHECK_EQ(NBD_ALWAYS, nbd_class(RCNODE_OP_SRV_TRIP, RCNODE_TRIP_REPORT));
    CHECK(nbd_allows(RCNODE_OP_SRV_TRIP, RCNODE_TRIP_REPORT, false, false));
}

TEST_CASE(every_op_is_judged_by_the_table)
{
    unsigned always = 0u, app = 0u, panel = 0u;
    for (unsigned op = 0u; op < 256u; ++op) {
        for (unsigned on = 0u; on < 2u; ++on) {
            const nbd_class_t c = nbd_class((uint8_t)op, (uint8_t)on);
            for (unsigned m = 0u; m < 4u; ++m) {
                const bool bonded = (m & 1u) != 0u;
                const bool app_mode = (m & 2u) != 0u;
                const bool want = c == NBD_ALWAYS
                                  || (c == NBD_APP && (bonded || app_mode))
                                  || (c == NBD_PANEL && bonded);
                CHECK_EQ(want, nbd_allows((uint8_t)op, (uint8_t)on, bonded,
                                           app_mode));
            }
            always += c == NBD_ALWAYS;
            app += c == NBD_APP;
            panel += c == NBD_PANEL;
        }
    }
    /* 7 ops twice, POWER OFF and SOURCE OFF once; ARM, PEAKS, SETMV and
     * TRIP twice (channels 0 and 1), POWER ON once; 9 panel ops twice
     * (SRV_RUN, SRV_GRANT and SRV_WHO among them) and SOURCE PASS once. */
    CHECK_EQ(16u, always);
    CHECK_EQ(9u, app);
    CHECK_EQ(19u, panel);
    CHECK_EQ(NBD_NONE, nbd_class(RCNODE_OP_RUN, 0u));
    CHECK(!nbd_allows(RCNODE_OP_NAME, 0u, true, true));
}

TEST_CASE(a_bond_is_encrypted_authenticated_stored_and_16_bytes)
{
    CHECK(nbd_bonded(&k_bond));
    nbd_sec_t s = k_bond;
    s.key_size = 15u;
    CHECK(!nbd_bonded(&s));
    s = k_bond;
    s.encrypted = false;
    CHECK(!nbd_bonded(&s));
    s = k_bond;
    s.authenticated = false;
    CHECK(!nbd_bonded(&s));
    s = k_bond;
    s.bonded = false;
    CHECK(!nbd_bonded(&s));
    CHECK(!nbd_bonded(NULL));
}

/**
 * @brief The window's run from @p t0: open, a number after @p num_at ms.
 * @return The answer to the number.
 */
static nbd_ans_t number_after(nbd_pair_t *p, uint32_t t0, uint32_t num_at)
{
    nbd_init(p);
    (void)nbd_open(p, t0);
    (void)nbd_step(p, t0 + num_at);
    return nbd_number(p, 123456u, t0 + num_at);
}

TEST_CASE(a_pairing_is_taken_only_while_the_window_is_open)
{
    nbd_pair_t p;
    nbd_init(&p);
    CHECK_EQ(1u, nbd_sec_lvl(&p));
    CHECK_EQ(NBD_ANS_NO, nbd_number(&p, 1u, 0u));
    CHECK(!nbd_repeat(&p));
    const uint32_t t0 = 0xFFFFF000u; /* the 30s cross the clock's wrap */
    CHECK_EQ(NBD_ANS_NONE, number_after(&p, t0, NBD_OPEN_MS - 1u));
    CHECK_EQ(NBD_P_COMPARE, p.st);
    CHECK_EQ(123456u, p.num);
    CHECK_EQ(0u, nbd_sec_lvl(&p));
    CHECK_EQ(NBD_ANS_NO, number_after(&p, t0, NBD_OPEN_MS));
    CHECK_EQ(NBD_P_CLOSED, p.st);
    CHECK_EQ(1u, nbd_sec_lvl(&p));
}

TEST_CASE(the_window_closes_at_30s_and_counts_down)
{
    nbd_pair_t p;
    nbd_init(&p);
    CHECK(nbd_open(&p, 1000u));
    CHECK(nbd_repeat(&p));
    CHECK_EQ(30u, nbd_secs_left(&p, 1000u));
    CHECK_EQ(30u, nbd_secs_left(&p, 1001u));
    CHECK_EQ(1u, nbd_secs_left(&p, 1000u + NBD_OPEN_MS - 1u));
    CHECK_EQ(0u, nbd_secs_left(&p, 1000u + NBD_OPEN_MS));
    (void)nbd_step(&p, 1000u + NBD_OPEN_MS - 1u);
    CHECK_EQ(NBD_P_OPEN, p.st);
    (void)nbd_step(&p, 1000u + NBD_OPEN_MS);
    CHECK_EQ(NBD_P_CLOSED, p.st);
    CHECK_EQ(0u, nbd_secs_left(&p, 1000u + NBD_OPEN_MS));
}

TEST_CASE(the_operator_confirms_and_the_bond_is_kept)
{
    nbd_pair_t p;
    CHECK_EQ(NBD_ANS_NONE, number_after(&p, 0u, 5000u));
    CHECK(!nbd_open(&p, 5001u)); /* no reopening mid-comparison */
    CHECK_EQ(NBD_ANS_YES, nbd_confirm(&p, 5000u + NBD_CMP_MS - 1u));
    CHECK_EQ(NBD_P_WAIT, p.st);
    CHECK_EQ(NBD_ANS_NONE, nbd_confirm(&p, 5000u + NBD_CMP_MS));
    CHECK_EQ(NBD_R_KEEP, nbd_result(&p, 0, &k_bond, 40000u));
    CHECK_EQ(NBD_P_PAIRED, p.st);
    CHECK_EQ(1u, nbd_sec_lvl(&p));
    (void)nbd_step(&p, 40000u + NBD_NOTE_MS - 1u);
    CHECK_EQ(NBD_P_PAIRED, p.st);
    (void)nbd_step(&p, 40000u + NBD_NOTE_MS);
    CHECK_EQ(NBD_P_CLOSED, p.st);
}

TEST_CASE(a_comparison_runs_out_at_30s_and_answers_no)
{
    nbd_pair_t p;
    (void)number_after(&p, 0u, 0u);
    CHECK_EQ(30u, nbd_secs_left(&p, 0u));
    CHECK_EQ(NBD_ANS_NONE, nbd_step(&p, NBD_CMP_MS - 1u));
    CHECK_EQ(NBD_ANS_NO, nbd_step(&p, NBD_CMP_MS));
    CHECK_EQ(NBD_P_FAILED, p.st);
    CHECK_EQ(NBD_ANS_NONE, nbd_confirm(&p, NBD_CMP_MS));
}

TEST_CASE(a_tap_on_no_or_the_links_end_fails_the_pairing)
{
    nbd_pair_t p;
    (void)number_after(&p, 0u, 10u);
    CHECK_EQ(NBD_ANS_NO, nbd_refuse(&p, 20u));
    CHECK_EQ(NBD_P_FAILED, p.st);
    CHECK_EQ(NBD_ANS_NONE, nbd_refuse(&p, 21u));
    (void)number_after(&p, 0u, 10u);
    nbd_link_end(&p, 30u);
    CHECK_EQ(NBD_P_FAILED, p.st);
    (void)number_after(&p, 0u, 10u);
    (void)nbd_confirm(&p, 20u);
    nbd_link_end(&p, 30u);
    CHECK_EQ(NBD_P_FAILED, p.st);
    nbd_init(&p);
    (void)nbd_open(&p, 0u);
    nbd_link_end(&p, 1u); /* an open window outlives a link */
    CHECK_EQ(NBD_P_OPEN, p.st);
}

TEST_CASE(a_confirmed_pairing_that_never_ends_fails_at_30s)
{
    nbd_pair_t p;
    (void)number_after(&p, 0u, 0u);
    (void)nbd_confirm(&p, 100u);
    (void)nbd_step(&p, 100u + NBD_CMP_MS - 1u);
    CHECK_EQ(NBD_P_WAIT, p.st);
    CHECK_EQ(NBD_ANS_NONE, nbd_step(&p, 100u + NBD_CMP_MS));
    CHECK_EQ(NBD_P_FAILED, p.st);
}

TEST_CASE(a_link_without_a_bond_loses_its_keys)
{
    nbd_pair_t p;
    nbd_init(&p);
    nbd_sec_t jw = { true, false, true, 16u };
    CHECK_EQ(NBD_R_DROP, nbd_result(&p, 0, &jw, 0u));
    nbd_sec_t short_key = { true, true, true, 7u };
    CHECK_EQ(NBD_R_DROP, nbd_result(&p, 0, &short_key, 0u));
    /* A Just Works pairing inside the window: no number came. */
    (void)nbd_open(&p, 0u);
    CHECK_EQ(NBD_R_DROP, nbd_result(&p, 0, &jw, 10u));
    CHECK_EQ(NBD_P_OPEN, p.st);
    /* The bonded panel's link encrypted again while the window is open. */
    CHECK_EQ(NBD_R_KEEP, nbd_result(&p, 0, &k_bond, 20u));
    CHECK_EQ(NBD_P_OPEN, p.st);
    /* A failed encryption keeps nothing and drops nothing. */
    const nbd_sec_t none = { false, false, false, 0u };
    CHECK_EQ(NBD_R_KEEP, nbd_result(&p, 6, &none, 30u));
}

TEST_CASE(a_pairing_that_fails_or_ends_unauthenticated_shows_failed)
{
    nbd_pair_t p;
    (void)number_after(&p, 0u, 0u);
    (void)nbd_confirm(&p, 10u);
    const nbd_sec_t none = { false, false, false, 0u };
    CHECK_EQ(NBD_R_KEEP, nbd_result(&p, 3, &none, 20u));
    CHECK_EQ(NBD_P_FAILED, p.st);
    /* Encrypted before the operator confirmed: no bond of the node's. */
    (void)number_after(&p, 0u, 0u);
    CHECK_EQ(NBD_R_KEEP, nbd_result(&p, 0, &k_bond, 20u));
    CHECK_EQ(NBD_P_FAILED, p.st);
}

TEST_CASE(a_full_store_shows_and_a_hold_opens_again)
{
    nbd_pair_t p;
    nbd_init(&p);
    (void)nbd_open(&p, 0u);
    nbd_full(&p, 5u);
    CHECK_EQ(NBD_P_FULL, p.st);
    CHECK_EQ(1u, nbd_sec_lvl(&p));
    CHECK(nbd_open(&p, 6u));
    CHECK_EQ(NBD_P_OPEN, p.st);
}

/* SRV_RUN, begin and end: the panel's, so an unbonded central never opens
 * the RUN card or takes a run grant, APP MODE on or off. */
TEST_CASE(srv_run_needs_a_bond_whatever_app_mode)
{
    CHECK_EQ(RCNODE_BOND_PANEL, rcnode_srv_bond_class(RCNODE_OP_SRV_RUN, 0u));
    CHECK_EQ(NBD_PANEL, nbd_class(RCNODE_OP_SRV_RUN, 1u));
    for (uint8_t arg = 0u; arg < 2u; ++arg) {
        CHECK(!nbd_allows(RCNODE_OP_SRV_RUN, arg, false, true));   /* APP MODE on */
        CHECK(!nbd_allows(RCNODE_OP_SRV_RUN, arg, false, false));  /* APP MODE off */
        CHECK(nbd_allows(RCNODE_OP_SRV_RUN, arg, true, true));     /* bonded */
        CHECK(nbd_allows(RCNODE_OP_SRV_RUN, arg, true, false));
    }
    /* The ARM card's class stays the app's. */
    CHECK(nbd_allows(RCNODE_OP_SRV_ARM, 0u, false, true));
    CHECK(!nbd_allows(RCNODE_OP_SRV_ARM, 0u, false, false));
}

TEST_CASE(a_stored_bond_is_asked_to_encrypt_on_connect)
{
    /* Keys stored, the link plain: the Security Request goes. */
    CHECK(nbd_should_secure(true, false));
    /* Already encrypted (the panel starts encryption itself): none. */
    CHECK(!nbd_should_secure(true, true));
    /* No keys for the identity address: an unbonded app is never asked to
     * pair; it reads and, in APP MODE, writes as before. */
    CHECK(!nbd_should_secure(false, false));
    CHECK(!nbd_should_secure(false, true));
    /* The request failed (the central lost its key): the encryption's
     * failure keeps the keys, the link counts as unbonded. */
    nbd_pair_t p;
    nbd_init(&p);
    const nbd_sec_t plain = { false, false, false, 0u };
    CHECK_EQ(nbd_result(&p, 13, &plain, 100u), NBD_R_KEEP);
    CHECK(!nbd_bonded(&plain));
    /* Its Pairing Request in place of the encryption: refused outside the
     * window, the old keys kept; inside it they go and the pairing runs. */
    CHECK(!nbd_repeat(&p));
    CHECK(nbd_open(&p, 200u));
    CHECK(nbd_repeat(&p));
    /* The stored key taken: the link is a bond. */
    nbd_init(&p);
    CHECK_EQ(nbd_result(&p, 0, &k_bond, 300u), NBD_R_KEEP);
    CHECK(nbd_bonded(&k_bond));
}

/** @brief The store: what a read answers, and whether it takes a write. */
static struct {
    ncore_read_t got;
    uint8_t      v;
    bool         takes;
    ncore_rec_t  rec;
    unsigned     writes; /**< writes asked */
    uint8_t      asked;  /**< the last one's value */
} g_store;
static ncore_read_t store_get(void *ctx, const ncore_rec_t *r, void *buf,
                              size_t n)
{
    if (strcmp(r->ns, "kept") == 0) {
        return sf_get(ctx, r, buf, n);
    }
    g_store.rec = *r;
    *(uint8_t *)buf = g_store.v;    /* also with an error: not to be used */
    return g_store.got;
}
static bool store_set(void *ctx, const ncore_rec_t *r, const void *buf,
                      size_t n)
{
    if (strcmp(r->ns, "kept") == 0) {
        return sf_set(ctx, r, buf, n);
    }
    g_store.rec = *r;
    ++g_store.writes;
    g_store.asked = *(const uint8_t *)buf;
    if (g_store.takes) {
        g_store.v = *(const uint8_t *)buf;
        g_store.got = NCORE_READ_OK;
    }
    return g_store.takes;
}

/* ON is the default; a store that cannot be read may hold the OFF somebody
 * chose, so it gives OFF. */
TEST_CASE(app_mode_is_on_only_when_stored_on_or_never_stored)
{
    static const struct {
        ncore_read_t got;
        uint8_t v;
        bool on;
        uint8_t note;
    } k_case[] = {
        { NCORE_READ_NONE, 0u, true, NBD_APP_KEPT },
        { NCORE_READ_OK, 1u, true, NBD_APP_KEPT },
        { NCORE_READ_OK, 0u, false, NBD_APP_KEPT },
        { NCORE_READ_OK, 2u, false, NBD_APP_UNREAD },
        { NCORE_READ_OK, 255u, false, NBD_APP_UNREAD },
        { NCORE_READ_ERROR, 0u, false, NBD_APP_UNREAD },
        { NCORE_READ_ERROR, 1u, false, NBD_APP_UNREAD },
    };
    const ncore_store_t s = { .get = store_get, .set = store_set };
    for (size_t i = 0u; i < sizeof k_case / sizeof k_case[0]; ++i) {
        uint8_t note = 9u;
        sf_reset();
        g_store.got = k_case[i].got;
        g_store.v = k_case[i].v;
        CHECK_EQ(nbd_app_load(&s, &note), k_case[i].on);
        CHECK_EQ(note, k_case[i].note);
        CHECK_STR_EQ(g_store.rec.ns, "srvbond");
        CHECK_STR_EQ(g_store.rec.key, "app");
    }
}

TEST_CASE(an_app_mode_that_is_not_stored_is_written_again_until_it_is)
{
    const ncore_store_t s = { .get = store_get, .set = store_set };
    nbd_app_t a = { 0 };
    sf_reset();
    uint32_t now = UINT32_MAX - 15000u;      /* across the clock's wrap */
    g_store.got = NCORE_READ_OK;
    g_store.v = 1u;
    g_store.takes = false;
    CHECK(nbd_app_load(&s, &a.note));
    CHECK(!nbd_app_step(&a, &s, true, true, now));
    CHECK_EQ(a.note, NBD_APP_KEPT);
    g_store.writes = 0u;
    CHECK(!nbd_app_switch(&a, &s, false, now));
    CHECK_EQ(g_store.writes, 1u);
    CHECK_EQ(a.note, NBD_APP_UNSAVED);
    uint8_t note = 9u;
    CHECK(nbd_app_load(&s, &note));          /* a restart now: ON again */
    /* 10s, 20s, 40s ... up to 1h between the writes, each of them OFF, the
     * note standing: every step of 100ms counts for nothing before. */
    static const uint32_t k_wait[] = { 10u, 20u, 40u, 80u, 160u, 320u, 640u,
                                       1280u, 2560u, 3600u, 3600u };
    for (size_t i = 0u; i < sizeof k_wait / sizeof k_wait[0]; ++i) {
        const unsigned was = g_store.writes;
        for (uint32_t t = 0u; t + 100u < k_wait[i] * 1000u; t += 100u) {
            now += 100u;
            CHECK(!nbd_app_step(&a, &s, false, true, now));
        }
        CHECK_EQ(g_store.writes, was);
        now += 100u;
        CHECK(!nbd_app_step(&a, &s, false, true, now));
        CHECK_EQ(g_store.writes, was + 1u);
        CHECK_EQ(g_store.asked, 0u);         /* never ON */
        CHECK_EQ(a.note, NBD_APP_UNSAVED);
    }
    /* A day more at the longest wait: 24 writes. */
    const unsigned was = g_store.writes;
    for (uint32_t t = 0u; t < 86400u; t += 10u) {
        now += 10000u;
        (void)nbd_app_step(&a, &s, false, true, now);
    }
    CHECK_EQ(g_store.writes - was, 24u);
    /* An output on when the wait ends: written once none is. */
    g_store.takes = true;
    now += NBD_APP_AGAIN_MAX_MS;
    CHECK(!nbd_app_step(&a, &s, false, false, now));
    CHECK_EQ(a.note, NBD_APP_UNSAVED);
    CHECK(nbd_app_step(&a, &s, false, true, now + 100u));
    CHECK_EQ(a.note, NBD_APP_KEPT);
    CHECK(!nbd_app_load(&s, &note));
    CHECK_EQ(note, NBD_APP_KEPT);
    /* Stored: no write follows. */
    const unsigned done = g_store.writes;
    CHECK(!nbd_app_step(&a, &s, false, true, now + 2u * NBD_APP_AGAIN_MAX_MS));
    CHECK_EQ(g_store.writes, done);
    CHECK(nbd_app_switch(&a, &s, true, now));
    CHECK(nbd_app_load(&s, &note));
}

/* A mode nobody could read is not one to write: OFF would be stored over the
 * ON or OFF somebody chose. */
TEST_CASE(an_app_mode_that_cannot_be_read_is_not_written)
{
    const ncore_store_t s = { .get = store_get, .set = store_set };
    nbd_app_t a = { 0 };
    sf_reset();
    g_store.got = NCORE_READ_ERROR;
    g_store.takes = true;
    CHECK(!nbd_app_load(&s, &a.note));
    g_store.writes = 0u;
    CHECK(!nbd_app_step(&a, &s, false, true, NBD_APP_AGAIN_MAX_MS));
    CHECK_EQ(g_store.writes, 0u);
    CHECK_EQ(a.note, NBD_APP_UNREAD);
}

/* NVS drops a damaged record and answers that none is stored, which is ON. */
TEST_CASE(an_app_mode_off_that_is_lost_is_not_on)
{
    nbd_app_t a = { 0 };
    for (unsigned cut = 0u; cut <= 2u; ++cut) {
        sf_reset();
        CHECK(nbd_app_load(&k_sf, &a.note));     /* never stored */
        CHECK_EQ(a.note, NBD_APP_KEPT);
        CHECK_EQ(g_sf.changes, 0u);
        /* OFF, the power gone within the two writes. */
        g_sf.power = cut;
        CHECK_EQ(nbd_app_switch(&a, &k_sf, false, 0u), cut == 2u);
        g_sf.power = 9u;
        CHECK_EQ(nbd_app_load(&k_sf, &a.note), cut == 0u);
        CHECK_EQ(a.note, NBD_APP_KEPT);
        if (cut != 0u) {
            sf("srvbond", "app")->got = NCORE_READ_NONE;
            CHECK(!nbd_app_load(&k_sf, &a.note));
            CHECK_EQ(a.note, NBD_APP_UNREAD);
        }
    }
    /* Switched again: a mode like any other. */
    CHECK(nbd_app_switch(&a, &k_sf, true, 0u));
    CHECK(nbd_app_load(&k_sf, &a.note));
    CHECK_EQ(a.note, NBD_APP_KEPT);
}

int main(void)
{
    RUN(an_app_mode_off_that_is_lost_is_not_on);
    RUN(app_mode_is_on_only_when_stored_on_or_never_stored);
    RUN(an_app_mode_that_is_not_stored_is_written_again_until_it_is);
    RUN(an_app_mode_that_cannot_be_read_is_not_written);
    RUN(an_unbonded_app_does_its_writes_with_app_mode_on);
    RUN(an_unbonded_central_never_sends_the_panels_writes);
    RUN(stop_and_the_offs_pass_from_every_central);
    RUN(app_mode_off_leaves_reading_and_switching_off);
    RUN(every_op_is_judged_by_the_table);
    RUN(a_bond_is_encrypted_authenticated_stored_and_16_bytes);
    RUN(a_pairing_is_taken_only_while_the_window_is_open);
    RUN(the_window_closes_at_30s_and_counts_down);
    RUN(the_operator_confirms_and_the_bond_is_kept);
    RUN(a_comparison_runs_out_at_30s_and_answers_no);
    RUN(a_tap_on_no_or_the_links_end_fails_the_pairing);
    RUN(a_confirmed_pairing_that_never_ends_fails_at_30s);
    RUN(a_link_without_a_bond_loses_its_keys);
    RUN(a_pairing_that_fails_or_ends_unauthenticated_shows_failed);
    RUN(a_full_store_shows_and_a_hold_opens_again);
    RUN(srv_run_needs_a_bond_whatever_app_mode);
    RUN(a_stored_bond_is_asked_to_encrypt_on_connect);
    return test_summary("node_srv_bond");
}
