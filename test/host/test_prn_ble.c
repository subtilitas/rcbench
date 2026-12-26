/**
 * @file test_prn_ble.c
 * @brief A printer file's Bluetooth LE side (shared/ui/label/prn_ble.c): the
 *        profile a parsed file asks for, and the scan over several files.
 *
 * Under test: the T50M Pro file of record gives the Supvan profile the
 * panel ran on before the engine (k_supvan) in service, characteristics, roles, connection
 * parameters and the CCCD rule; a 16-bit service goes in the Bluetooth
 * base and is searched in 16 bits, 128-bit characteristics go least
 * significant byte first, one in the Bluetooth base found in its 16-bit
 * form too; `data` and `cmd`, and a `match svc` and an advertisement,
 * equal in either form of one UUID; a file without `rx`, with a `data` other than
 * `cmd`, or with parameters the machine refuses has no profile, and the
 * output is cleared; the profile brings a link up against the scripted
 * printer and takes a long write without response; a machine's scan over
 * two files lists each device as its own file with its score, hides a
 * device neither file matches, and keeps the first of equal scores.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ble_capture.h"
#include "ble_sim.h"
#include "print_ctl.h"
#include "prn_ble.h"
#include "prn_fixture.h"

/** @brief The T50M Pro file's text and spec. */
static char s_txt[PRN_FILE_MAX + 1u];
/** @brief Its length. */
static size_t s_n;
/** @brief The T50M Pro spec. */
static prn_spec_t s_t50;
/** @brief A second file, a Phomemo-like printer. */
static prn_spec_t s_m110;
/** @brief A scratch spec. */
static prn_spec_t s_x;
/** @brief The profile under test. */
static prn_ble_profile_t s_p;

/**
 * @brief The T50M Pro text with whole lines replaced.
 * @param from  Lines to replace, each a full line without its LF.
 * @param to    Their replacements, "" to drop the line.
 * @param n     How many.
 * @param out   Receives the text.
 * @param cap   Its size.
 * @return The length.
 */
static size_t edited(const char *const *from, const char *const *to,
                     unsigned n, char *out, size_t cap)
{
    size_t o = 0u;
    const char *p = s_txt;
    const char *end = s_txt + s_n;
    while (p < end) {
        const char *lf = memchr(p, '\n', (size_t)(end - p));
        const size_t len = lf != NULL ? (size_t)(lf - p) : (size_t)(end - p);
        const char *put = NULL;
        for (unsigned i = 0; i < n; ++i) {
            if (strlen(from[i]) == len && memcmp(p, from[i], len) == 0) {
                put = to[i];
            }
        }
        const char *src = put != NULL ? put : p;
        const size_t sl = put != NULL ? strlen(put) : len;
        if (put == NULL || sl > 0u) {
            if (o + sl + 1u < cap) {
                memcpy(out + o, src, sl);
                o += sl;
                out[o++] = '\n';
            }
        }
        p += len + 1u;
    }
    return o;
}

/**
 * @brief Load the T50M Pro file and build the second file from it.
 * @return true when both parsed.
 */
static bool load(void)
{
    if (!prn_load_t50m(&s_t50, s_txt, &s_n)) {
        return false;
    }
    static const char *const from[] = {
        "id supvan-t50m-pro",
        "match oui A4:93:40",
        "service 0000e0ff-3c17-d293-8e48-14fe2e4da212",
        "chr rx FFE1 notify write write_nr",
        "chr cmd FFE9 write write_nr",
        "chr other FFEA notify",
        "cccd next",
    };
    static const char *const to[] = {
        "id test-m110",
        "match name M110\nmatch svc FF00",
        "service FF00",
        "chr rx FF03 notify",
        "chr cmd FF02 write write_nr",
        "",
        "cccd discover",
    };
    static char buf[PRN_FILE_MAX + 1u];
    const size_t n = edited(from, to, 7u, buf, sizeof buf);
    prn_perr_t e;
    const bool ok = prn_parse(buf, n, "test-m110.prn", &s_m110, &e);
    if (!ok) {
        printf("      test-m110: E%02u line %u\n", e.code, e.line);
    }
    return ok;
}

/** @brief The vendor service 0000e0ff-3c17-d293-8e48-14fe2e4da212, least
 *         significant byte first. */
static const uint8_t k_svc[16] = { 0x12, 0xA2, 0x4D, 0x2E, 0xFE, 0x14,
                                   0x48, 0x8E, 0x93, 0xD2, 0x17, 0x3C,
                                   0xFF, 0xE0, 0x00, 0x00 };

/** @brief The Supvan profile as written by hand for the T50M Pro: FFE1
 *         STREAM, FFE9 CMD, FFEA named, 20 to 40ms, latency 0, 4s, the
 *         CCCD after FFE1's value. */
static const bleu_profile_t k_supvan = {
    .svc = k_svc,
    .chr = {
        { .uuid = NULL, .role = BLEU_ROLE_STREAM, .flags = 0u,
          .uuid16 = 0xFFE1u },
        { .uuid = NULL, .role = BLEU_ROLE_CMD, .flags = 0u,
          .uuid16 = 0xFFE9u },
        { .uuid = NULL, .role = BLEU_ROLE_NONE, .flags = 0u,
          .uuid16 = 0xFFEAu },
    },
    .chr_n = 3u,
    .conn = { .itvl_min = 16u, .itvl_max = 32u, .latency = 0u,
              .supervision = 400u, .scan_itvl = BLEU_CONN_SCAN_ITVL,
              .scan_window = BLEU_CONN_SCAN_WINDOW },
    .cccd_next = true,
};

TEST_CASE(the_t50m_file_gives_the_built_in_profile)
{
    CHECK(load());
    CHECK(prn_profile_of(&s_t50, &s_p));
    const bleu_profile_t *p = &s_p.p;
    const bleu_profile_t *q = &k_supvan;
    CHECK(bleu_profile_valid(p));
    CHECK(p->svc == s_p.svc);
    CHECK(memcmp(p->svc, q->svc, 16u) == 0);
    CHECK_EQ(p->chr_n, q->chr_n);
    for (unsigned i = 0; i < q->chr_n; ++i) {
        CHECK_EQ(p->chr[i].role, q->chr[i].role);
        CHECK_EQ(p->chr[i].uuid16, q->chr[i].uuid16);
        CHECK(p->chr[i].uuid == NULL);
        CHECK_EQ(p->chr[i].flags, 0u);
    }
    CHECK_EQ(p->conn.itvl_min, q->conn.itvl_min);
    CHECK_EQ(p->conn.itvl_max, q->conn.itvl_max);
    CHECK_EQ(p->conn.latency, q->conn.latency);
    CHECK_EQ(p->conn.supervision, q->conn.supervision);
    CHECK_EQ(p->conn.scan_itvl, q->conn.scan_itvl);
    CHECK_EQ(p->conn.scan_window, q->conn.scan_window);
    CHECK_EQ(p->cccd_next, q->cccd_next);
    CHECK(p->cccd_next);
    /* no advertising of its own: the scan lists by the files */
    CHECK(p->adv_svc == NULL);
    CHECK(p->adv_oui == NULL);
    CHECK_EQ(p->adv_uuid16, 0u);
    CHECK_EQ(bleu_uuid16_of(p->svc), 0u);
}

TEST_CASE(a_16_bit_service_goes_in_the_base_and_128_bit_uuids_reversed)
{
    CHECK(load());
    CHECK(prn_profile_of(&s_m110, &s_p));
    CHECK_EQ(bleu_uuid16_of(s_p.p.svc), 0xFF00u);
    CHECK(memcmp(s_p.p.svc, bleu_uuid_base, 12u) == 0);
    CHECK_EQ(s_p.p.chr_n, 2u);
    CHECK_EQ(s_p.p.chr[0].role, BLEU_ROLE_STREAM);
    CHECK_EQ(s_p.p.chr[0].uuid16, 0xFF03u);
    CHECK_EQ(s_p.p.chr[1].role, BLEU_ROLE_CMD);
    CHECK_EQ(s_p.p.chr[1].uuid16, 0xFF02u);
    CHECK(!s_p.p.cccd_next);
    /* a 128-bit rx: its text order reversed, no 16-bit form */
    s_x = s_m110;
    s_x.chr[PRN_CHR_RX].uuid.len = 16u;
    for (unsigned i = 0; i < 16u; ++i) {
        s_x.chr[PRN_CHR_RX].uuid.b[i] = (uint8_t)(0xA0u + i);
    }
    s_x.service.len = 16u;
    memcpy(s_x.service.b, s_x.chr[PRN_CHR_RX].uuid.b, 16u);
    s_x.service.b[15] = 0x55u;
    CHECK(prn_profile_of(&s_x, &s_p));
    CHECK(s_p.p.chr[0].uuid == s_p.chr[0]);
    CHECK_EQ(s_p.p.chr[0].uuid16, 0u);
    CHECK_EQ(s_p.chr[0][0], 0xAFu);
    CHECK_EQ(s_p.chr[0][15], 0xA0u);
    CHECK_EQ(s_p.svc[0], 0x55u);
    CHECK_EQ(s_p.svc[15], 0xA0u);
    CHECK_EQ(bleu_uuid16_of(s_p.p.svc), 0u);
}

TEST_CASE(a_file_the_machine_cannot_drive_has_no_profile)
{
    CHECK(load());
    memset(&s_p, 0x5A, sizeof s_p);
    CHECK(!prn_profile_of(NULL, &s_p));
    CHECK_EQ(s_p.p.chr_n, 0u);
    CHECK(!prn_profile_of(&s_t50, NULL));
    /* no rx: no STREAM */
    s_x = s_t50;
    s_x.chr[PRN_CHR_RX].used = false;
    CHECK(!prn_profile_of(&s_x, &s_p));
    /* a data characteristic other than cmd */
    s_x = s_t50;
    s_x.chr[PRN_CHR_DATA] = s_x.chr[PRN_CHR_OTHER];
    CHECK(!prn_profile_of(&s_x, &s_p));
    /* ...and the same as cmd is taken */
    s_x.chr[PRN_CHR_DATA] = s_x.chr[PRN_CHR_CMD];
    CHECK(prn_profile_of(&s_x, &s_p));
    CHECK_EQ(s_p.p.chr_n, 3u);
    /* parameters the machine refuses: a supervision of 4s is not over
     * twice an interval of 4s; the output is cleared */
    s_x = s_t50;
    s_x.conn[1] = 3200u;
    memset(&s_p, 0x5A, sizeof s_p);
    CHECK(!prn_profile_of(&s_x, &s_p));
    CHECK(s_p.p.svc == NULL);
    CHECK_EQ(s_p.p.chr_n, 0u);
    /* a service of neither length */
    s_x = s_t50;
    s_x.service.len = 4u;
    CHECK(!prn_profile_of(&s_x, &s_p));
}

TEST_CASE(a_base_form_characteristic_is_found_in_16_bits_too)
{
    CHECK(load());
    /* FFE1 and FFE9 spelt as 0000ffe1-0000-1000-8000-00805f9b34fb etc. */
    static const uint8_t base_be[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x10, 0x00, 0x80, 0x00, 0x00, 0x80,
                                         0x5F, 0x9B, 0x34, 0xFB };
    s_x = s_t50;
    for (unsigned r = PRN_CHR_CMD; r <= PRN_CHR_RX; ++r) {
        if (r == PRN_CHR_DATA) {
            continue;
        }
        prn_uuid_t *u = &s_x.chr[r].uuid;
        const uint8_t hi = u->b[0];
        const uint8_t lo = u->b[1];
        memcpy(u->b, base_be, 16u);
        u->b[2] = hi;
        u->b[3] = lo;
        u->len = 16u;
    }
    static prn_ble_profile_t prof;
    CHECK(prn_profile_of(&s_x, &prof));
    CHECK_EQ(prof.p.chr[0].uuid16, 0xFFE1u);
    CHECK_EQ(prof.p.chr[1].uuid16, 0xFFE9u);
    CHECK(prof.p.chr[0].uuid != NULL);
    /* the printer declares both in 16 bits: the link comes up */
    static bsim_t sim;
    bsim_init(&sim);
    sim.mtu = 240u;
    sim.chr[0] = (bsim_chr_t){ H_TX_DEF, H_TX_VAL,
                               BLEU_PROP_NOTIFY | BLEU_PROP_WRITE, NULL };
    sim.chr[1] = (bsim_chr_t){ H_RX_DEF, H_RX_VAL,
                               BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR, NULL };
    sim.chr16[0] = 0xFFE1u;
    sim.chr16[1] = 0xFFE9u;
    sim.nchr = 2u;
    static bleu_t b;
    bleu_init(&b);
    CHECK(bleu_setup(&b, &prof.p, 5u));
    bleu_bind(&b, &k_cap_addr, 0);
    bleu_enable(&b, true, 0);
    (void)bsim_until(&sim, &b, 0, 2000u, bsim_can_send);
    CHECK(bleu_link_up(&b));
    CHECK_EQ(b.rx_val, H_RX_VAL);
    /* a vendor 128-bit UUID keeps no 16-bit form */
    s_x.chr[PRN_CHR_RX].uuid.b[0] = 0x12u;
    CHECK(prn_profile_of(&s_x, &prof));
    CHECK_EQ(prof.p.chr[0].uuid16, 0u);
}

/** @brief 0000ff00-0000-1000-8000-00805f9b34fb, text order. */
static const uint8_t k_ff00_text[16] = { 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00,
                                         0x10, 0x00, 0x80, 0x00, 0x00, 0x80,
                                         0x5F, 0x9B, 0x34, 0xFB };

TEST_CASE(one_uuid_in_either_form_is_one_characteristic_and_one_match)
{
    CHECK(load());
    /* data spelt 0000ffe9-0000-1000-8000-00805f9b34fb is cmd FFE9 */
    s_x = s_t50;
    prn_uuid_t *d = &s_x.chr[PRN_CHR_DATA].uuid;
    s_x.chr[PRN_CHR_DATA].used = true;
    d->len = 16u;
    memcpy(d->b, k_ff00_text, 16u);
    d->b[2] = 0xFFu;
    d->b[3] = 0xE9u;
    CHECK(prn_profile_of(&s_x, &s_p));
    d->b[3] = 0xEAu;
    CHECK(!prn_profile_of(&s_x, &s_p));
    /* match svc in 128 bits finds a 16-bit FF00 advertisement */
    s_x = s_m110;
    for (unsigned i = 0; i < s_x.nmatch; ++i) {
        if (s_x.match[i].kind == PRN_M_SVC) {
            s_x.match[i].len = 16u;
            memcpy(s_x.match[i].b, k_ff00_text, 16u);
        }
    }
    const prn_spec_t *specs[1] = { &s_x };
    prn_ble_files_t files = { specs, 1u };
    const bleu_addr_t addr = { { 1, 2, 3, 4, 5, 6 }, BLEU_ADDR_RANDOM };
    static const uint8_t ad16[] = { 0x03, 0x03, 0x00, 0xFF, 0x05, 0x09, 'M',
                                    '1', '1', '0' };
    bleu_adv_t a;
    (void)bleu_adv_parse(ad16, sizeof ad16, &a);
    bleu_match_t m = { 0u, 0u };
    CHECK(prn_ble_match(&files, &addr, &a, &m));
    CHECK_EQ(m.score, 3u);
    /* match svc FF00 finds FF00 advertised in the base's 128 bits */
    uint8_t ad128[2 + 16 + 6] = { 0x11, 0x07 };
    for (unsigned k = 0; k < 16u; ++k) {
        ad128[2u + k] = k_ff00_text[15u - k];
    }
    memcpy(ad128 + 18, (const uint8_t[]){ 0x05, 0x09, 'M', '1', '1', '0' },
           6u);
    (void)bleu_adv_parse(ad128, sizeof ad128, &a);
    CHECK_EQ(a.n128, 1u);
    specs[0] = &s_m110;
    m.score = 0u;
    CHECK(prn_ble_match(&files, &addr, &a, &m));
    CHECK_EQ(m.score, 3u);
    /* ...and in 128 bits too */
    specs[0] = &s_x;
    m.score = 0u;
    CHECK(prn_ble_match(&files, &addr, &a, &m));
    CHECK_EQ(m.score, 3u);
    /* another UUID still is not it */
    static const uint8_t other[] = { 0x03, 0x03, 0x01, 0xFF, 0x05, 0x09, 'M',
                                     '1', '1', '0' };
    (void)bleu_adv_parse(other, sizeof other, &a);
    CHECK(!prn_ble_match(&files, &addr, &a, &m));
}

TEST_CASE(the_profile_brings_the_printer_up_and_writes_without_response)
{
    CHECK(load());
    static prn_ble_profile_t prof;
    CHECK(prn_profile_of(&s_t50, &prof));
    static bsim_t sim;
    bsim_init(&sim);
    sim.mtu = 240u;
    sim.chr[0] = (bsim_chr_t){ H_TX_DEF, H_TX_VAL,
                               BLEU_PROP_NOTIFY | BLEU_PROP_WRITE, NULL };
    sim.chr[1] = (bsim_chr_t){ H_RX_DEF, H_RX_VAL,
                               BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR, NULL };
    sim.chr16[0] = 0xFFE1u;
    sim.chr16[1] = 0xFFE9u;
    sim.nchr = 2u;
    static bleu_t b;
    bleu_init(&b);
    CHECK(bleu_setup(&b, &prof.p, 5u));
    bleu_bind(&b, &k_cap_addr, 0);
    bleu_enable(&b, true, 0);
    const uint32_t t = bsim_until(&sim, &b, 0, 2000u, bsim_can_send);
    CHECK(bleu_link_up(&b));
    CHECK_EQ(b.cccd, H_TX_VAL + 1u);
    CHECK_EQ(bsim_count(&sim, BLEU_ACT_DISC_DSCS), 0u);
    CHECK_EQ(bsim_nth(&sim, BLEU_ACT_DISC_SVC, 0)->a.h1, 0u);
    CHECK(bleu_send_ext_nr(&b, 128u, t));
    bsim_run(&sim, &b, t, t + 3u);
    CHECK_EQ(b.wr, BLEU_WR_OK);
    CHECK_EQ(bsim_last(&sim, BLEU_ACT_WRITE_NR_EXT)->a.h1, H_RX_VAL);
}

/**
 * @brief An ADV event into @p b at @p t.
 * @param b    The machine.
 * @param a    The advertiser.
 * @param ad   The AD bytes.
 * @param n    Their count.
 * @param t    The clock.
 */
static void adv(bleu_t *b, const bleu_addr_t *a, const uint8_t *ad, size_t n,
                uint32_t t)
{
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = BLEU_EV_ADV;
    e.addr = *a;
    e.rssi = -50;
    memcpy(e.data, ad, n);
    e.len = (uint8_t)n;
    (void)bleu_event(b, &e, t);
}

TEST_CASE(a_scan_over_two_files_lists_each_device_as_its_file)
{
    CHECK(load());
    static const prn_spec_t *specs[2];
    specs[0] = &s_t50;
    specs[1] = &s_m110;
    static prn_ble_files_t files;
    files.spec = specs;
    files.n = 2u;
    static bleu_t b;
    bleu_init(&b);
    bleu_set_match(&b, prn_ble_match, &files);
    bleu_enable(&b, true, 0);
    CHECK(bleu_scan(&b, 0));
    bleu_act_t act;
    while (bleu_step(&b, 0, &act)) { }
    /* the T50M Pro: its public address prefix, a name only */
    static const uint8_t t50_ad[] = { 0x05, 0x09, 'T', '0', '2', '0' };
    const bleu_addr_t t50 = { { 0x71, 0xFA, 0x30, 0x40, 0x93, 0xA4 },
                              BLEU_ADDR_PUBLIC };
    adv(&b, &t50, t50_ad, sizeof t50_ad, 1);
    /* the M110: its name and FF00 in one report */
    static const uint8_t m_ad[] = { 0x03, 0x03, 0x00, 0xFF, 0x09, 0x09, 'M',
                                    '1', '1', '0', '-', 'A', 'B', 'C' };
    const bleu_addr_t m110 = { { 1, 2, 3, 4, 5, 6 }, BLEU_ADDR_RANDOM };
    adv(&b, &m110, m_ad, sizeof m_ad, 2);
    /* FF00 without the name, and the name without FF00: neither file */
    static const uint8_t ff00[] = { 0x03, 0x03, 0x00, 0xFF };
    static const uint8_t name[] = { 0x05, 0x09, 'M', '1', '1', '0' };
    const bleu_addr_t x = { { 7, 7, 7, 7, 7, 7 }, BLEU_ADDR_RANDOM };
    const bleu_addr_t y = { { 8, 8, 8, 8, 8, 8 }, BLEU_ADDR_RANDOM };
    adv(&b, &x, ff00, sizeof ff00, 3);
    adv(&b, &y, name, sizeof name, 4);
    /* the T50M Pro's prefix as a random address: not the maker's */
    bleu_addr_t rnd = t50;
    rnd.type = BLEU_ADDR_RANDOM;
    rnd.val[0] = 0x72u;
    adv(&b, &rnd, t50_ad, sizeof t50_ad, 5);
    CHECK_EQ(b.list.found_n, 2u);
    CHECK_EQ(b.list.hidden, 3u);
    const bleu_dev_t *d0 = &b.list.found[0];
    const bleu_dev_t *d1 = &b.list.found[1];
    if (d0->match == 1u) {
        const bleu_dev_t *t = d0;
        d0 = d1;
        d1 = t;
    }
    CHECK(bleu_addr_eq(&d0->addr, &t50));
    CHECK_EQ(d0->match, 0u);
    CHECK_EQ(d0->score, 4u);
    CHECK(bleu_addr_eq(&d1->addr, &m110));
    CHECK_EQ(d1->match, 1u);
    CHECK_EQ(d1->score, 3u);
    CHECK_STR_EQ(d1->name, "M110-ABC");
}

TEST_CASE(the_best_score_wins_and_equal_scores_keep_the_first)
{
    CHECK(load());
    /* a name-only copy of the M110 file scores 2, the full one 3 */
    s_x = s_m110;
    s_x.nmatch = 0u;
    for (unsigned i = 0; i < s_m110.nmatch; ++i) {
        if (s_m110.match[i].kind != PRN_M_SVC) {
            s_x.match[s_x.nmatch++] = s_m110.match[i];
        }
    }
    const prn_spec_t *specs[3] = { &s_x, &s_m110, &s_m110 };
    prn_ble_files_t files = { specs, 3u };
    static const uint8_t m_ad[] = { 0x03, 0x03, 0x00, 0xFF, 0x05, 0x09, 'M',
                                    '1', '1', '0' };
    bleu_adv_t a;
    (void)bleu_adv_parse(m_ad, sizeof m_ad, &a);
    const bleu_addr_t addr = { { 1, 2, 3, 4, 5, 6 }, BLEU_ADDR_RANDOM };
    bleu_match_t m = { 0u, 0u };
    CHECK(prn_ble_match(&files, &addr, &a, &m));
    CHECK_EQ(m.idx, 1u);
    CHECK_EQ(m.score, 3u);
    /* the name alone: the name-only file, first of the three */
    (void)bleu_adv_parse(m_ad + 4, sizeof m_ad - 4u, &a);
    CHECK(prn_ble_match(&files, &addr, &a, &m));
    CHECK_EQ(m.idx, 0u);
    CHECK_EQ(m.score, 2u);
    /* a NULL entry is skipped; nothing matches nothing */
    specs[0] = NULL;
    CHECK(!prn_ble_match(&files, &addr, &a, &m));
    files.n = 0u;
    CHECK(!prn_ble_match(&files, &addr, &a, &m));
    CHECK(!prn_ble_match(NULL, &addr, &a, &m));
    CHECK(!prn_ble_match(&files, NULL, &a, &m));
}

int main(void)
{
    RUN(the_t50m_file_gives_the_built_in_profile);
    RUN(a_16_bit_service_goes_in_the_base_and_128_bit_uuids_reversed);
    RUN(a_file_the_machine_cannot_drive_has_no_profile);
    RUN(a_base_form_characteristic_is_found_in_16_bits_too);
    RUN(one_uuid_in_either_form_is_one_characteristic_and_one_match);
    RUN(the_profile_brings_the_printer_up_and_writes_without_response);
    RUN(a_scan_over_two_files_lists_each_device_as_its_file);
    RUN(the_best_score_wins_and_equal_scores_keep_the_first);
    return test_summary("prn_ble");
}
