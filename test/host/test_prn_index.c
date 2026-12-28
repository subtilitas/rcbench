/**
 * @file
 * @brief The printer files' index (shared/ui/label/prn_index.c,
 *        prn_index_build.c): card files and built-in files listed with
 *        their facts or their refusal, the 16-file limit, which file drives
 *        an id (PLAN section 3.5, row by row), the order of precedence of
 *        a scan, its match and the bound printer's best file.
 *
 * Under test:
 * - the built-in T50M Pro file is listed as a file in force;
 * - 16 card files are read and the 17th and later are counted in over,
 *   with no entry; an unread file is E32;
 * - a card file of the built-in's id and a higher version drives it; the
 *   same or a lower version leaves the built-in; a refused one leaves the
 *   built-in and is listed with its code and line; a card file of a new id
 *   drives it; an id no file loads has no driver;
 * - a refused file's id is its name before `.prn`; a file over 8,192B or
 *   empty is E01; a file whose id differs from its name is E17;
 * - the scan's match picks the highest score; equal scores go to the
 *   built-in file, then to the card file of the lower id; a refused or a
 *   shadowed file never matches;
 * - the best file for a bound printer from its address and name.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "bleuart.h"
#include "prn_fixture.h"
#include "prn_index.h"
#include "../../shared/ui/label/prn_index_test.h"

/** @brief Fail the case and return when @p c is false. */
#define REQUIRE(c)                                                         \
    do {                                                                   \
        if (!(c)) {                                                        \
            T_FAIL("required: %s", #c);                                    \
            return;                                                        \
        }                                                                  \
    } while (0)

/** @brief The T50M Pro text of record. */
static char s_txt[PRN_FILE_MAX + 1u];
/** @brief Its length. */
static size_t s_n;
/** @brief A changed copy. */
static char s_out[PRN_FILE_MAX + 2u];
/** @brief The parse scratch. */
static prn_spec_t s_scratch;
/** @brief The index under test. */
static prn_index_t s_x;

/**
 * @brief The T50M Pro text with the lines that start with a key replaced:
 *        `id`, `name`, `version` and the `match` lines.
 * @param id      the id
 * @param name    the name
 * @param version the version
 * @param match   the match lines, each ending in LF; NULL keeps the file's
 * @return the length of s_out
 */
static size_t variant(const char *id, const char *name, unsigned version,
                      const char *match)
{
    size_t o = 0u;
    const char *p = s_txt;
    const char *end = s_txt + s_n;
    bool matched = false;
    while (p < end) {
        const char *lf = memchr(p, '\n', (size_t)(end - p));
        const size_t len = lf != NULL ? (size_t)(lf - p) : (size_t)(end - p);
        char line[160];
        int k = -1;
        if (len >= 3u && strncmp(p, "id ", 3u) == 0) {
            k = snprintf(line, sizeof(line), "id %s\n", id);
        } else if (len >= 5u && strncmp(p, "name ", 5u) == 0) {
            k = snprintf(line, sizeof(line), "name %s\n", name);
        } else if (len >= 8u && strncmp(p, "version ", 8u) == 0) {
            k = snprintf(line, sizeof(line), "version %u\n", version);
        } else if (match != NULL && len >= 6u
                   && strncmp(p, "match ", 6u) == 0) {
            k = matched ? 0 : snprintf(line, sizeof(line), "%s", match);
            matched = true;
        }
        if (k < 0) {
            memcpy(s_out + o, p, len);
            o += len;
            s_out[o++] = '\n';
        } else {
            memcpy(s_out + o, line, (size_t)k);
            o += (size_t)k;
        }
        p += len + 1u;
    }
    return o;
}

/**
 * @brief Add a card file built by variant().
 * @return the entry
 */
static int add_card(const char *file, const char *id, const char *name,
                    unsigned version, const char *match)
{
    const size_t n = variant(id, name, version, match);
    return prn_index_add(&s_x, file, s_out, n, false, &s_scratch);
}

/** @brief The index with the built-in files only. */
static void fresh(void)
{
    prn_index_clear(&s_x);
    (void)prn_index_add_builtins(&s_x, &s_scratch);
}

/** @brief An advertisement for the matcher. */
static prn_adv_t adv_of(const uint8_t addr[6], bool pub, const char *name)
{
    prn_adv_t a;
    memset(&a, 0, sizeof(a));
    memcpy(a.addr, addr, 6u);
    a.addr_public = pub;
    a.name = name;
    return a;
}

TEST_CASE(the_built_in_file_is_listed_in_force)
{
    REQUIRE(prn_load_t50m(&s_scratch, s_txt, &s_n));
    fresh();
    CHECK_EQ(s_x.n, 1u);
    CHECK_EQ(s_x.card, 0u);
    CHECK(s_x.e[0].builtin);
    CHECK_EQ(s_x.e[0].code, 0u);
    CHECK_STR_EQ(s_x.e[0].file, "supvan-t50m-pro.prn");
    CHECK_STR_EQ(s_x.e[0].id, "supvan-t50m-pro");
    CHECK_STR_EQ(s_x.e[0].name, "T50M PRO");
    CHECK_EQ(s_x.e[0].version, 1u);
    CHECK_EQ(s_x.e[0].nmatch, 1u);
    CHECK_EQ(prn_index_driver(&s_x, "supvan-t50m-pro"), 0);
    CHECK(prn_index_in_force(&s_x, 0));
    CHECK_EQ(prn_index_driver(&s_x, "niimbot-b1"), -1);
    CHECK_EQ(prn_index_driver(&s_x, ""), -1);
    CHECK_EQ(prn_index_driver(&s_x, NULL), -1);
    CHECK_EQ(prn_index_driver(NULL, "supvan-t50m-pro"), -1);
    /* A second set of built-ins stops at PRN_INDEX_BUILTIN. */
    for (unsigned i = 0u; i < PRN_INDEX_BUILTIN + 2u; ++i) {
        (void)prn_index_add_builtins(&s_x, &s_scratch);
    }
    unsigned built = 0u;
    for (unsigned i = 0u; i < s_x.n; ++i) {
        built += s_x.e[i].builtin ? 1u : 0u;
    }
    CHECK_EQ(built, PRN_INDEX_BUILTIN);
    CHECK_EQ(s_x.over, 0u);
}

TEST_CASE(sixteen_card_files_are_read_and_the_17th_is_counted)
{
    fresh();
    char file[PRN_INDEX_FILE];
    char id[PRN_ID_MAX + 1u];
    for (unsigned i = 0u; i < PRN_INDEX_CARD; ++i) {
        snprintf(id, sizeof(id), "printer-%02u", i);
        snprintf(file, sizeof(file), "%s.prn", id);
        const int k = add_card(file, id, "P", 1u, NULL);
        CHECK_EQ(k, (int)i + 1);
        CHECK_EQ(s_x.e[k].code, 0u);
    }
    CHECK_EQ(s_x.card, PRN_INDEX_CARD);
    CHECK_EQ(s_x.over, 0u);
    /* The 17th: no entry, counted. */
    CHECK_EQ(add_card("printer-16.prn", "printer-16", "P", 1u, NULL), -1);
    CHECK_EQ(prn_index_add_unread(&s_x, "printer-17.prn"), -1);
    CHECK_EQ(s_x.over, 2u);
    CHECK_EQ(s_x.n, 1u + PRN_INDEX_CARD);
    CHECK_EQ(prn_index_driver(&s_x, "printer-16"), -1);
    CHECK_EQ(prn_index_driver(&s_x, "printer-15"), 16);
    /* An unread file is E32 at line 0 and counts toward the 16. */
    fresh();
    const int u = prn_index_add_unread(&s_x, "niimbot-b1.prn");
    CHECK_EQ(u, 1);
    CHECK_EQ(s_x.e[u].code, PRN_INDEX_E_READ);
    CHECK_EQ(s_x.e[u].line, 0u);
    CHECK_STR_EQ(s_x.e[u].id, "niimbot-b1");
    CHECK_EQ(s_x.card, 1u);
    CHECK_EQ(prn_index_refused(&s_x, "niimbot-b1"), u);
    CHECK_EQ(prn_index_add(NULL, "a.prn", s_txt, s_n, false, &s_scratch), -1);
    CHECK_EQ(prn_index_add(&s_x, NULL, s_txt, s_n, false, &s_scratch), -1);
    CHECK_EQ(prn_index_add(&s_x, "a.prn", s_txt, s_n, false, NULL), -1);
}

TEST_CASE(a_card_file_of_a_higher_version_drives_the_built_in_id)
{
    /* Row 1: same id, version 2 above the built-in's 1. */
    fresh();
    const int c = add_card("supvan-t50m-pro.prn", "supvan-t50m-pro",
                           "T50M PRO", 2u, NULL);
    CHECK_EQ(s_x.e[c].code, 0u);
    CHECK_EQ(s_x.e[c].version, 2u);
    CHECK_EQ(prn_index_driver(&s_x, "supvan-t50m-pro"), c);
    CHECK(prn_index_in_force(&s_x, c));
    CHECK(!prn_index_in_force(&s_x, 0));
    /* Row 2: the same version, and a lower one (version 1 is the least
     * a file may give): the built-in drives it. */
    fresh();
    const int same = add_card("supvan-t50m-pro.prn", "supvan-t50m-pro",
                              "T50M PRO", 1u, NULL);
    CHECK_EQ(s_x.e[same].code, 0u);
    CHECK_EQ(prn_index_driver(&s_x, "supvan-t50m-pro"), 0);
    CHECK(!prn_index_in_force(&s_x, same));
    CHECK(prn_index_in_force(&s_x, 0));
}

TEST_CASE(a_refused_card_file_leaves_the_built_in_and_shows_its_line)
{
    /* Row 3: a card file of the built-in's id with an error. */
    fresh();
    size_t n = variant("supvan-t50m-pro", "T50M PRO", 2u, NULL);
    /* "mtu_min 131" with a value out of 23 to 247: E07. */
    char *mtu = strstr(s_out, "mtu_min ");
    REQUIRE(mtu != NULL);
    memcpy(mtu, "mtu_min 999", 11u);
    unsigned line = 1u;
    for (const char *q = s_out; q < mtu; ++q) {
        line += *q == '\n' ? 1u : 0u;
    }
    const int r = prn_index_add(&s_x, "supvan-t50m-pro.prn", s_out, n, false,
                                &s_scratch);
    REQUIRE(r >= 0);
    CHECK_EQ(s_x.e[r].code, 7u);
    CHECK_EQ(s_x.e[r].line, line);
    CHECK_STR_EQ(s_x.e[r].id, "supvan-t50m-pro");
    CHECK_STR_EQ(s_x.e[r].name, "");
    CHECK_EQ(s_x.e[r].version, 0u);
    CHECK_EQ(s_x.e[r].nmatch, 0u);
    CHECK_EQ(prn_index_driver(&s_x, "supvan-t50m-pro"), 0);
    CHECK_EQ(prn_index_refused(&s_x, "supvan-t50m-pro"), r);
    CHECK(!prn_index_in_force(&s_x, r));
    /* A refused file of a new id: no driver, the refusal kept. */
    n = variant("niimbot-b1", "NIIMBOT B1", 2u, NULL);
    s_out[n - 2u] = 'x';                /* "end" -> "enx": E06 */
    const int nb = prn_index_add(&s_x, "niimbot-b1.prn", s_out, n, false,
                                 &s_scratch);
    CHECK_EQ(s_x.e[nb].code, 6u);
    CHECK_EQ(prn_index_driver(&s_x, "niimbot-b1"), -1);
    CHECK_EQ(prn_index_refused(&s_x, "niimbot-b1"), nb);
    CHECK_EQ(prn_index_refused(&s_x, "phomemo-m110"), -1);
    /* A refused file's id is its name before .prn in any case. */
    const int up = prn_index_add(&s_x, "PHOMEMO-M110.PRN", "x", 1u, false,
                                 &s_scratch);
    CHECK_STR_EQ(s_x.e[up].id, "PHOMEMO-M110");
    CHECK(s_x.e[up].code != 0u);
}

TEST_CASE(a_card_file_of_a_new_id_drives_it_and_odd_files_are_refused)
{
    /* Row 4: a new id. */
    fresh();
    const int b1 = add_card("niimbot-b1.prn", "niimbot-b1", "NIIMBOT B1", 2u,
                            "match name B1-\n");
    CHECK_EQ(s_x.e[b1].code, 0u);
    CHECK_STR_EQ(s_x.e[b1].name, "NIIMBOT B1");
    CHECK_EQ(prn_index_driver(&s_x, "niimbot-b1"), b1);
    CHECK(!s_x.e[b1].builtin);
    /* Row 5: an id no file loads. */
    CHECK_EQ(prn_index_driver(&s_x, "dymo-letratag"), -1);
    /* E17: the id differs from the file's name. */
    const int e17 = add_card("other.prn", "niimbot-b2", "B2", 1u, NULL);
    CHECK_EQ(s_x.e[e17].code, 17u);
    CHECK_STR_EQ(s_x.e[e17].id, "other");
    /* E01: empty, and over 8,192B. */
    const int empty = prn_index_add(&s_x, "e.prn", NULL, 0u, false,
                                    &s_scratch);
    CHECK_EQ(s_x.e[empty].code, 1u);
    const int big = prn_index_add(&s_x, "b.prn", s_out, PRN_FILE_MAX + 1u,
                                  false, &s_scratch);
    CHECK_EQ(s_x.e[big].code, 1u);
    CHECK_EQ(s_x.e[big].line, 0u);
    /* A long name is kept cut and refused. */
    const int lng = prn_index_add(&s_x,
                                  "a-name-longer-than-thirty-one-bytes.prn",
                                  "x", 1u, false, &s_scratch);
    CHECK_EQ(strlen(s_x.e[lng].file), PRN_INDEX_FILE - 1u);
    CHECK_EQ(strlen(s_x.e[lng].id), PRN_ID_MAX);
    CHECK(s_x.e[lng].code != 0u);
}

TEST_CASE(the_order_puts_built_in_files_first_then_card_ids)
{
    fresh();
    const int z = add_card("zz-printer.prn", "zz-printer", "ZZ", 1u, NULL);
    const int a = add_card("aa-printer.prn", "aa-printer", "AA", 1u, NULL);
    const int shadow = add_card("supvan-t50m-pro.prn", "supvan-t50m-pro",
                                "T50M PRO", 1u, NULL);
    (void)prn_index_add(&s_x, "bad.prn", "x", 1u, false, &s_scratch);
    uint8_t order[PRN_INDEX_MAX];
    const unsigned n = prn_index_order(&s_x, order, PRN_INDEX_MAX);
    CHECK_EQ(n, 3u);
    CHECK_EQ(order[0], 0u);
    CHECK_EQ(order[1], (uint8_t)a);
    CHECK_EQ(order[2], (uint8_t)z);
    CHECK(!prn_index_in_force(&s_x, shadow));
    /* Room for 2 keeps the first 2 in force found. */
    CHECK_EQ(prn_index_order(&s_x, order, 2u), 2u);
    CHECK_EQ(prn_index_order(NULL, order, 2u), 0u);
}

TEST_CASE(a_scan_picks_the_best_score_and_ties_go_by_precedence)
{
    static const uint8_t t50[6] = { 0xA4, 0x93, 0x40, 0x30, 0xFA, 0x71 };
    static const uint8_t other[6] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
    fresh();
    /* A card file that matches the T50M Pro's OUI too (score 4: a tie
     * with the built-in), and one of OUI and name (score 6). */
    const int tie = add_card("aa-clone.prn", "aa-clone", "CLONE", 1u,
                             "match oui A4:93:40\n");
    const int both = add_card("zz-named.prn", "zz-named", "NAMED", 1u,
                              "match oui A4:93:40\nmatch name T02\n");
    prn_adv_t adv = adv_of(t50, true, "T0205C2608247368");
    unsigned sc = 0u;
    CHECK_EQ(prn_index_best(&s_x, &adv, &sc), both);
    CHECK_EQ(sc, 6u);
    adv.name = "OTHER";
    CHECK_EQ(prn_index_best(&s_x, &adv, &sc), 0);   /* the built-in wins */
    CHECK_EQ(sc, 4u);
    CHECK_EQ(prn_index_score(&s_x, tie, &adv), 4u);
    /* Without the built-in, the lower card id wins the tie. */
    prn_index_clear(&s_x);
    const int zz = add_card("zz-oui.prn", "zz-oui", "ZZ", 1u,
                            "match oui A4:93:40\n");
    const int aa = add_card("aa-oui.prn", "aa-oui", "AA", 1u,
                            "match oui A4:93:40\n");
    CHECK_EQ(prn_index_best(&s_x, &adv, &sc), aa);
    CHECK_EQ(prn_index_score(&s_x, zz, &adv), 4u);
    /* A random address has no OUI. */
    adv.addr_public = false;
    CHECK_EQ(prn_index_best(&s_x, &adv, &sc), -1);
    CHECK_EQ(sc, 0u);
    /* An address no file names. */
    adv = adv_of(other, true, NULL);
    CHECK_EQ(prn_index_best(&s_x, &adv, &sc), -1);
    CHECK_EQ(prn_index_score(&s_x, -1, &adv), 0u);
    CHECK_EQ(prn_index_score(&s_x, 99, &adv), 0u);
}

TEST_CASE(the_bleuart_match_lists_a_device_as_its_file)
{
    fresh();
    const int b1 = add_card("niimbot-b1.prn", "niimbot-b1", "NIIMBOT B1", 2u,
                            "match name B1-\n");
    /* A refused file and a shadowed one never match. */
    (void)prn_index_add(&s_x, "b1-bad.prn", "x", 1u, false, &s_scratch);
    (void)add_card("supvan-t50m-pro.prn", "supvan-t50m-pro", "T50M PRO", 1u,
                   "match name B1-\n");
    static const uint8_t named_ad[] = { 7, 0x09, 'B', '1', '-', 'A', 'B',
                                        'C' };
    bleu_adv_t a;
    (void)bleu_adv_parse(named_ad, sizeof named_ad, &a);
    const bleu_addr_t rnd = { { 1, 2, 3, 4, 5, 6 }, BLEU_ADDR_RANDOM };
    bleu_match_t m = { 0u, 0u };
    CHECK(prn_index_match(&s_x, &rnd, &a, &m));
    CHECK_EQ(m.idx, (uint8_t)b1);
    CHECK_EQ(m.score, 2u);
    /* The T50M Pro's address: the built-in, by its OUI. */
    const bleu_addr_t t50 = { { 0x71, 0xFA, 0x30, 0x40, 0x93, 0xA4 },
                              BLEU_ADDR_PUBLIC };
    (void)bleu_adv_parse(NULL, 0u, &a);
    CHECK(prn_index_match(&s_x, &t50, &a, &m));
    CHECK_EQ(m.idx, 0u);
    CHECK_EQ(m.score, 4u);
    /* Nothing for a device no file names, and for NULLs. */
    CHECK(!prn_index_match(&s_x, &rnd, &a, &m));
    CHECK(!prn_index_match(NULL, &rnd, &a, &m));
    CHECK(!prn_index_match(&s_x, NULL, &a, &m));
    CHECK(!prn_index_match(&s_x, &rnd, NULL, &m));
    CHECK(!prn_index_match(&s_x, &rnd, &a, NULL));
}

TEST_CASE(the_bound_printer_gets_its_best_file_and_the_copy_is_kept)
{
    fresh();
    const int b1 = add_card("niimbot-b1.prn", "niimbot-b1", "NIIMBOT B1", 2u,
                            "match iname b1-\n");
    CHECK_EQ(prn_index_best_for(&s_x, "A4:93:40:30:FA:71 P", ""), 0);
    CHECK_EQ(prn_index_best_for(&s_x, "C0:01:02:03:04:05 P", "B1-1234"), b1);
    CHECK_EQ(prn_index_best_for(&s_x, "C0:01:02:03:04:05 P", NULL), -1);
    CHECK_EQ(prn_index_best_for(&s_x, "not an address", "B1-1234"), -1);
    CHECK_EQ(prn_index_best_for(NULL, "A4:93:40:30:FA:71 P", ""), -1);
    prn_index_show(&s_x);
    CHECK_EQ(prn_index_now()->n, s_x.n);
    CHECK_STR_EQ(prn_index_now()->e[b1].id, "niimbot-b1");
    prn_index_show(prn_index_now());   /* itself: kept */
    CHECK_EQ(prn_index_now()->n, s_x.n);
    prn_index_show(NULL);
    CHECK_EQ(prn_index_now()->n, 0u);
}

int main(void)
{
    RUN(the_built_in_file_is_listed_in_force);
    RUN(sixteen_card_files_are_read_and_the_17th_is_counted);
    RUN(a_card_file_of_a_higher_version_drives_the_built_in_id);
    RUN(a_refused_card_file_leaves_the_built_in_and_shows_its_line);
    RUN(a_card_file_of_a_new_id_drives_it_and_odd_files_are_refused);
    RUN(the_order_puts_built_in_files_first_then_card_ids);
    RUN(a_scan_picks_the_best_score_and_ties_go_by_precedence);
    RUN(the_bleuart_match_lists_a_device_as_its_file);
    RUN(the_bound_printer_gets_its_best_file_and_the_copy_is_kept);
    return test_summary("prn_index");
}
