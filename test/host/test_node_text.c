/**
 * @file
 * @brief The words on the nodes' own screens (shared/text's node_text.def):
 *        every German converts what its English converts, the faces hold
 *        every letter, and each reader gives the English where a text has
 *        no German.
 *
 * The failures this is about: a German format that reads other arguments
 * than its call passes; a letter that draws as '?'; an EN-only text whose
 * NULL reaches a drawing; a text that follows another language than the one
 * asked for.  That the texts fit their places is checked by the suites of
 * the screens.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "node_srv_rail.h"
#include "node_srv_view.h"
#include "node_text.h"
#include "rcnode.h"
#include "text_rules.h"

/** @brief One entry of the table. */
typedef struct {
    const char *id;   /**< its name */
    int         value; /**< its enumerator */
    const char *en;   /**< the English */
    const char *de;   /**< the German, NULL for the English */
} row_t;

/** @brief The display and touch nodes' entries. */
static const row_t k_node[] = {
#define UI_NODE_TEXT(id, en, de) { #id, (int)(id), (en), (de) },
#include "node_text.def"
};

/** @brief The servo node's entries. */
static const row_t k_srv[] = {
#define UI_NODE_SRV_TEXT(id, en, de) { #id, (int)(id), (en), (de) },
#include "node_text.def"
};

/** @brief The refused ON's entries. */
static const row_t k_note[] = {
#define UI_NODE_NOTE(id, en, de) { #id, (int)(id), (en), (de) },
#include "node_text.def"
};

/** @brief The entries of an array. */
#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/**
 * @brief The rules of ui_text.def for some entries.
 * @param r The entries.  @param n Their count.
 */
static void rules(const row_t *r, int n)
{
    for (int i = 0; i < n; ++i) {
        CHECK_EQ(r[i].value, i);
        CHECK(r[i].en != NULL);
        if (!in_text_faces(r[i].en)
            || (r[i].de != NULL && !in_text_faces(r[i].de))) {
            T_FAIL("%s has a letter the fonts lack", r[i].id);
        }
        if (r[i].de != NULL) {
            same_conversions(r[i].id, r[i].en, r[i].de);
            CHECK(r[i].de[0] != '\0');
        }
    }
}

TEST_CASE(every_entry_keeps_to_the_tables_rules)
{
    CHECK_EQ(N(k_node), NS_TX_COUNT);
    CHECK_EQ(N(k_srv), NSS_T_COUNT);
    CHECK_EQ(N(k_note), NSR_N_COUNT);
    rules(k_node, N(k_node));
    rules(k_srv, N(k_srv));
    rules(k_note, N(k_note));
}

/** @brief What a reader has to give for an entry in German. */
static const char *german(const row_t *r)
{
    return r->de != NULL ? r->de : r->en;
}

TEST_CASE(a_text_without_german_shows_its_english)
{
    int en_only = 0;
    for (int i = 0; i < N(k_node); ++i) {
        CHECK_STR_EQ(ns_text(RCNODE_LANG_EN, i), k_node[i].en);
        CHECK_STR_EQ(ns_text(RCNODE_LANG_DE, i), german(&k_node[i]));
        CHECK_STR_EQ(ns_text(7u, i), k_node[i].en);
        en_only += k_node[i].de == NULL ? 1 : 0;
    }
    CHECK(en_only > 0);
    en_only = 0;
    for (int i = 0; i < N(k_srv); ++i) {
        CHECK_STR_EQ(nss_text(i, RCNODE_LANG_EN), k_srv[i].en);
        CHECK_STR_EQ(nss_text(i, RCNODE_LANG_DE), german(&k_srv[i]));
        CHECK_STR_EQ(nss_text(i, 7u), k_srv[i].en);
        en_only += k_srv[i].de == NULL ? 1 : 0;
    }
    CHECK(en_only > 0);
    CHECK_STR_EQ(ns_text(RCNODE_LANG_DE, -1), "");
    CHECK_STR_EQ(ns_text(RCNODE_LANG_DE, NS_TX_COUNT), "");
    CHECK_STR_EQ(nss_text(-1, RCNODE_LANG_DE), "");
    CHECK_STR_EQ(nss_text(NSS_T_COUNT, RCNODE_LANG_DE), "");
}

TEST_CASE(a_note_follows_the_language_of_each_call)
{
    static const struct {
        uint8_t     lang;    /**< the call's language */
        const char *text;    /**< what it gives */
    } k_call[] = {
        { RCNODE_LANG_EN, "REFUSED: NO ANSWER, TRY AGAIN" },
        { RCNODE_LANG_DE, "ABGELEHNT: KEINE ANTWORT, NOCHMAL" },
        { RCNODE_LANG_EN, "REFUSED: NO ANSWER, TRY AGAIN" },
        { 7u, "REFUSED: NO ANSWER, TRY AGAIN" },
    };
    node_srv_view_t v;
    memset(&v, 0, sizeof v);
    v.pw_result = NODE_SRV_PWR_NO_ANSWER;
    char b[64];
    for (size_t i = 0; i < sizeof k_call / sizeof k_call[0]; ++i) {
        CHECK(nsr_note_text(&v, k_call[i].lang, b, sizeof b) > 0u);
        CHECK_STR_EQ(b, k_call[i].text);
    }
}

int main(void)
{
    RUN(every_entry_keeps_to_the_tables_rules);
    RUN(a_text_without_german_shows_its_english);
    RUN(a_note_follows_the_language_of_each_call);
    return test_summary("node_text");
}
