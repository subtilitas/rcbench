/**
 * @file
 * @brief A plane renamed and deleted on the card (plane_store.h): what goes
 *         along and what stays, the names refused, a full and a write-protected
 *         card, and for each call on the card one that fails and one at which
 *         the card is pulled out: the list then has the old plane or the new
 *         state, whole.
 *
 * Then a folder left under two names, and a save into the remains of a deleted
 * plane.  The card is plane_card_rig.h's.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "plane_card_rig.h"
#include "plane_rig.h"

#define BATCHES 40u

static char g_text[PLANE_STORE_BUF];
static plane_done_t g_done;

static plane_st_t run(const plane_req_t *q)
{
    plane_store_run(&k_card_io, q, g_text, sizeof(g_text), &g_done);
    return (plane_st_t)g_done.result;
}

static plane_req_t request(plane_req_op_t op, const char *name)
{
    plane_req_t q;
    memset(&q, 0, sizeof(q));
    q.op = (uint8_t)op;
    (void)snprintf(q.name, sizeof(q.name), "%s", name);
    return q;
}

static plane_st_t ask(plane_req_op_t op, const char *name)
{
    plane_req_t q = request(op, name);
    q.force = true;
    return run(&q);
}

static plane_st_t rename_to(const char *name, const char *to)
{
    plane_req_t q = request(PLANE_REQ_RENAME, name);
    (void)snprintf(q.to, sizeof(q.to), "%s", to);
    q.force = true;
    return run(&q);
}

/* A request as the panel's driver asks it: again while files of a deleted
 * plane are in the way. */
static plane_st_t run_on(const plane_req_t *q, size_t len)
{
    static char text[PLANE_STORE_BUF];
    memcpy(text, g_text, len);
    for (int i = 0; i < 100; ++i) {
        memcpy(g_text, text, len);
        const plane_st_t st = run(q);
        if (st != PLANE_ST_MORE) {
            return st;
        }
    }
    return PLANE_ST_MORE;
}

/* DELETE and the sweeps the panel asks for after it. */
static plane_st_t delete_all(const char *name)
{
    const plane_st_t st = ask(PLANE_REQ_DELETE, name);
    for (int i = 0; st == PLANE_ST_OK && !g_done.end && i < 100; ++i) {
        CHECK_EQ(ask(PLANE_REQ_SWEEP, name), PLANE_ST_OK);
    }
    return st;
}

static const char *batch_of(const char *name, unsigned number)
{
    static char path[PLANE_BATCH_PATH_SIZE];
    CHECK_EQ(plane_batch_path(path, sizeof(path), name, number), FM_NAME_OK);
    return path;
}

/* The plane "Wing" with its batches, a plane beside it, a servo's run. */
static void card(unsigned batches)
{
    pcard_fresh();
    plane_t p = fresh(PLANE_DELTA);
    pcard_plane("Wing", &p);
    p = fresh(PLANE_GLIDER);
    pcard_plane("Other", &p);
    for (unsigned i = 1u; i <= batches; ++i) {
        char text[24];
        (void)snprintf(text, sizeof(text), "batch %u", i);
        pcard_put(batch_of("Wing", i), text, strlen(text));
    }
    pcard_dir("Servos/KST_X10-00001");
    pcard_put("Servos/KST_X10-00001/auto_001.csv", "run", 3u);
}

/* Files and folders whose path starts with @p head. */
static unsigned under(const char *head)
{
    unsigned n = 0u;
    for (int i = 0; i < PCARD_FILES; ++i) {
        n += (g_card.f[i].used
              && strncmp(g_card.f[i].path, head, strlen(head)) == 0) ? 1u : 0u;
    }
    return n;
}

/* The list has "Other" and the plane @p name, or "Other" alone for NULL. */
static void list_has(const char *name)
{
    CHECK_EQ(ask(PLANE_REQ_LIST, ""), PLANE_ST_OK);
    CHECK(g_done.end);
    CHECK_EQ(g_done.count, (name != NULL) ? 2 : 1);
    const unsigned other = strcmp(g_done.plane[0].name, "Other") == 0 ? 0u : 1u;
    CHECK_STR_EQ(g_done.plane[other].name, "Other");
    if (name != NULL && g_done.count == 2u) {
        CHECK_STR_EQ(g_done.plane[1u - other].name, name);
        CHECK_EQ(g_done.plane[1u - other].err, PLANE_FILE_OK);
        CHECK_EQ(g_done.plane[1u - other].type, PLANE_DELTA);
    }
}

/* Every batch of a plane is read as it was. */
static void batches_read(const char *name, unsigned batches)
{
    for (unsigned i = 1u; i <= batches; ++i) {
        char text[24];
        plane_req_t q = request(PLANE_REQ_BATCH_READ, name);
        q.batch = (uint16_t)i;
        (void)snprintf(text, sizeof(text), "batch %u", i);
        CHECK_EQ(run(&q), PLANE_ST_OK);
        CHECK_EQ(g_done.len, strlen(text));
        CHECK(memcmp(g_text, text, g_done.len) == 0);
    }
}

TEST_CASE(a_renamed_plane_keeps_its_file_and_its_batches)
{
    card(3u);
    CHECK_EQ(rename_to("Wing", "Zephyr 2"), PLANE_ST_OK);
    CHECK_STR_EQ(g_done.name, "Zephyr 2");
    list_has("Zephyr 2");
    batches_read("Zephyr 2", 3u);
    CHECK_EQ(under("Planes/Wing"), 0);
    CHECK_EQ(under("Planes/Zephyr 2"), 5);      /* no note is left */
    CHECK_EQ(ask(PLANE_REQ_READ, "Wing"), PLANE_ST_MISSING);
    /* Its own name in another case, and the name it has. */
    CHECK_EQ(rename_to("Zephyr 2", "ZEPHYR 2"), PLANE_ST_OK);
    CHECK_STR_EQ(pcard_find("Planes/Zephyr 2")->path, "Planes/ZEPHYR 2");
    list_has("ZEPHYR 2");
    CHECK_EQ(rename_to("ZEPHYR 2", "ZEPHYR 2"), PLANE_ST_OK);
    batches_read("ZEPHYR 2", 3u);
}

TEST_CASE(a_rename_takes_no_name_in_use)
{
    card(1u);
    CHECK_EQ(rename_to("Wing", "OTHER"), PLANE_ST_EXISTS);
    pcard_put("Planes/notes", "x", 1u);          /* a file of that name */
    CHECK_EQ(rename_to("Wing", "Notes"), PLANE_ST_EXISTS);
    CHECK(pcard_find("Planes/notes") != NULL);
    pcard_dir("Planes/Mine");                    /* a person's own folder */
    pcard_put("Planes/Mine/photo.jpg", "x", 1u);
    CHECK_EQ(rename_to("Wing", "mine"), PLANE_ST_EXISTS);
    CHECK(pcard_find("Planes/Mine/photo.jpg") != NULL);
    CHECK_EQ(rename_to("Wing", "a/b"), PLANE_ST_ARG);
    CHECK_EQ(rename_to("Gone", "New"), PLANE_ST_MISSING);
    list_has("Wing");
    batches_read("Wing", 1u);
    /* An empty folder, and one with a piece of a first save, are free. */
    pcard_dir("Planes/Empty");
    CHECK_EQ(rename_to("Wing", "EMPTY"), PLANE_ST_OK);
    list_has("EMPTY");
    pcard_dir("Planes/Cut");
    pcard_put("Planes/Cut/plane.new", "rcbench pl", 10u);
    CHECK_EQ(rename_to("EMPTY", "Tail"), PLANE_ST_OK);
    CHECK_EQ(rename_to("Tail", "cut"), PLANE_ST_OK);
    batches_read("cut", 1u);
    CHECK(pcard_find("Planes/cut/plane.new") == NULL);
    g_card.fail_walk = true;
    CHECK_EQ(rename_to("cut", "Wing"), PLANE_ST_READ);
}

TEST_CASE(a_deleted_plane_takes_its_batches_and_nothing_else)
{
    card(BATCHES);
    pcard_put("Planes/Wing/batch_001.new", "x", 1u);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_OK);
    CHECK(!g_done.end);                 /* a request takes a part of them */
    CHECK(under("Planes/Wing/") >= BATCHES + 2u - PLANE_SWEEP_FILES);
    CHECK_EQ(ask(PLANE_REQ_READ, "Wing"), PLANE_ST_MISSING);
    plane_req_t q = request(PLANE_REQ_BATCH_READ, "Wing");
    q.batch = (uint16_t)BATCHES;
    CHECK_EQ(run(&q), PLANE_ST_MISSING);
    CHECK_EQ(delete_all("Wing"), PLANE_ST_OK);
    CHECK_EQ(under("Planes/Wing"), 0);
    list_has(NULL);
    CHECK(pcard_find("Servos/KST_X10-00001/auto_001.csv") != NULL);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_MISSING);
    CHECK_EQ(ask(PLANE_REQ_SWEEP, "Other"), PLANE_ST_OK);
    list_has(NULL);                     /* a sweep takes no plane that is one */
    CHECK(pcard_find("Planes/Other/plane.csv") != NULL);
    /* A person's own files stay, and their folder with them. */
    card(2u);
    pcard_put("Planes/Wing/photo.jpg", "x", 1u);
    pcard_put("Planes/Wing/batch_0x1.csv", "x", 1u);
    pcard_dir("Planes/Wing/batch_003.csv");
    pcard_put("Planes/Wing/batch_ 01.csv", "x", 1u);
    pcard_put("Planes/Wing/batch_001.txt", "x", 1u);
    pcard_put("Planes/Wing/match_001.csv", "x", 1u);
    CHECK_EQ(delete_all("Wing"), PLANE_ST_OK);
    CHECK_EQ(under("Planes/Wing"), 7);
    list_has(NULL);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "a/b"), PLANE_ST_ARG);
    CHECK_EQ(ask(PLANE_REQ_SWEEP, "a/b"), PLANE_ST_ARG);
}

/* Another card's plane of the same name, or a file changed since. */
TEST_CASE(a_plane_that_is_not_the_one_read_is_kept)
{
    card(1u);
    CHECK_EQ(ask(PLANE_REQ_READ, "Wing"), PLANE_ST_OK);
    const uint32_t crc = g_done.crc;
    const plane_t p = fresh(PLANE_MOTOR);
    pcard_plane("Wing", &p);
    for (int op = 0; op < 2; ++op) {
        plane_req_t q = request(op == 0 ? PLANE_REQ_DELETE : PLANE_REQ_RENAME,
                                "Wing");
        (void)snprintf(q.to, sizeof(q.to), "Tail");
        q.crc = crc;
        CHECK_EQ(run(&q), PLANE_ST_CHANGED);
        CHECK_EQ(under("Planes/Wing"), 3);
        CHECK_EQ(ask(PLANE_REQ_READ, "Wing"), PLANE_ST_OK);
    }
    plane_req_t q = request(PLANE_REQ_DELETE, "Wing");
    q.crc = g_done.crc;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    list_has(NULL);
}

TEST_CASE(a_full_and_a_protected_card)
{
    card(2u);
    g_card.room = pcard_used();
    CHECK_EQ(rename_to("Wing", "Tail"), PLANE_ST_FULL);
    CHECK_EQ(under("Planes/Wing"), 4);
    list_has("Wing");
    CHECK_EQ(delete_all("Wing"), PLANE_ST_OK);   /* deleting makes room */
    CHECK_EQ(under("Planes/Wing"), 0);
    card(2u);
    g_card.deny = true;
    CHECK_EQ(rename_to("Wing", "Tail"), PLANE_ST_DENIED);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_DENIED);
    list_has("Wing");
    batches_read("Wing", 2u);
}

/* A call that fails, or a card pulled out at it; then the card as it is. */
static void fault(int n, bool pull)
{
    g_card.fail_after = pull ? 0 : n;
    g_card.pull_after = pull ? n : 0;
}

static void fault_over(void)
{
    g_card.fail_after = 0;
    g_card.pull_after = 0;
    g_card.mounted = true;
}

TEST_CASE(a_rename_cut_at_any_call_leaves_one_whole_plane)
{
    for (int pull = 0; pull < 2; ++pull) {
        unsigned olds = 0u, news = 0u;
        for (int n = 1; n < 40; ++n) {
            card(2u);
            fault(n, pull != 0);
            const plane_st_t st = rename_to("Wing", "Tail");
            fault_over();
            CHECK_EQ(ask(PLANE_REQ_LIST, ""), PLANE_ST_OK);
            CHECK_EQ(g_done.count, 2);
            const bool done = strcmp(g_done.plane[1].name, "Tail") == 0;
            const char *now = done ? "Tail" : "Wing";
            if (st != PLANE_ST_UNSURE) {
                CHECK_EQ(done, st == PLANE_ST_OK);
            }
            olds += done ? 0u : 1u;
            news += done ? 1u : 0u;
            list_has(now);
            batches_read(now, 2u);
            CHECK_EQ(under("Planes/Wing") + under("Planes/Tail"), 4);
            CHECK_EQ(rename_to(now, "Next"), PLANE_ST_OK);
            CHECK_EQ(delete_all("Next"), PLANE_ST_OK);
            list_has(NULL);
        }
        CHECK(olds > 3u);
        CHECK(news > 3u);
    }
}

TEST_CASE(a_deletion_cut_at_any_call_leaves_the_plane_or_none)
{
    for (int pull = 0; pull < 2; ++pull) {
        unsigned olds = 0u, news = 0u;
        for (int n = 1; n < 80; ++n) {
            card(BATCHES);
            fault(n, pull != 0);
            const plane_st_t st = ask(PLANE_REQ_DELETE, "Wing");
            for (int i = 0; st == PLANE_ST_OK && !g_done.end && i < 9; ++i) {
                (void)ask(PLANE_REQ_SWEEP, "Wing");
            }
            fault_over();
            CHECK_EQ(ask(PLANE_REQ_LIST, ""), PLANE_ST_OK);
            const bool there = g_done.count == 2u;
            if (st != PLANE_ST_UNSURE) {
                CHECK(there == (st != PLANE_ST_OK && st != PLANE_ST_LEFT));
            }
            olds += there ? 1u : 0u;
            news += there ? 0u : 1u;
            if (there) {
                list_has("Wing");
                batches_read("Wing", BATCHES);
                CHECK_EQ(under("Planes/Wing"), BATCHES + 2u);
                continue;
            }
            /* What is left goes with the lists that follow. */
            for (int i = 0; i < 4; ++i) {
                list_has(NULL);
            }
            CHECK_EQ(under("Planes/Wing/"), 0);
        }
        CHECK(olds > 2u);
        CHECK(news > 3u);
    }
}

/* FatFs writes the new entry of a renamed folder before it takes the old one
 * out: a power loss between the two leaves one folder under both names. */
static void twice(const char *left)
{
    card(2u);
    g_card.cut_rename = left;
    CHECK_EQ(rename_to("Wing", "Tail"), PLANE_ST_UNSURE);
    g_card.cut_rename = NULL;
    g_card.mounted = true;
    const bool whole_name = strcmp(left, "Planes/Wing") == 0;
    char file[48];
    (void)snprintf(file, sizeof(file), "%s/plane.csv", left);
    CHECK(pcard_find(file) != NULL);
    for (int i = 0; i < 2; ++i) {
        list_has("Tail");
        CHECK_EQ(g_done.total, 0);      /* no folder to rename in FILES */
    }
    batches_read("Tail", 2u);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Tail"), PLANE_ST_TWICE);
    CHECK_EQ(rename_to("Tail", "Next"), PLANE_ST_TWICE);
    if (whole_name) {
        CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_TWICE);
        CHECK_EQ(rename_to("Wing", "Next"), PLANE_ST_TWICE);
        CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_EXISTS);
    }
    const plane_t p = fresh(PLANE_DELTA);
    plane_req_t q = request(PLANE_REQ_SAVE, "Tail");
    q.force = true;
    q.len = plane_file_format(&p, g_text, sizeof(g_text));
    CHECK_EQ(run(&q), PLANE_ST_OK);
    list_has("Tail");
    /* Not even with a call that fails, at any place. */
    for (int n = 1; n < 30; ++n) {
        fault(n, false);
        CHECK(ask(PLANE_REQ_DELETE, "Tail") != PLANE_ST_OK);
        fault(n, false);
        CHECK(rename_to("Tail", "Next") != PLANE_ST_OK);
        fault_over();
    }
    batches_read("Tail", 2u);
    CHECK(!g_card.crossed);
    /* A computer took the old name off: a plane as any other. */
    g_card.twin[1][0] = '\0';
    list_has("Tail");
    CHECK(pcard_find("Planes/Tail/plane.ren") == NULL);
    batches_read("Tail", 2u);
    CHECK_EQ(delete_all("Tail"), PLANE_ST_OK);
    CHECK_EQ(under("Planes/Tail"), 0);
    CHECK(!g_card.crossed);
}

/* The old name whole, and as the two forms of its short one. */
TEST_CASE(a_folder_under_two_names_is_one_plane)
{
    twice("Planes/Wing");
    twice("Planes/WING~1");
    twice("Planes/WI~E77D");
}

/* A rename to other letters of the same name, cut: both spellings stand on
 * the card, and the note says which counts. */
TEST_CASE(one_name_in_two_cases_is_one_plane)
{
    card(2u);
    g_card.cut_rename = "Planes/Wing";
    CHECK_EQ(rename_to("Wing", "WING"), PLANE_ST_UNSURE);
    g_card.cut_rename = NULL;
    g_card.mounted = true;
    list_has("WING");
    CHECK_EQ(ask(PLANE_REQ_DELETE, "WING"), PLANE_ST_TWICE);
    CHECK_EQ(rename_to("WING", "Tail"), PLANE_ST_TWICE);
    batches_read("WING", 2u);
    CHECK(!g_card.crossed);
}

/* The card did the rename and answers an error: what it holds counts. */
TEST_CASE(a_rename_done_with_an_error_is_done)
{
    static const char *const k_to[] = { "Tail", "WING" };
    for (size_t i = 0u; i < 2u; ++i) {
        card(2u);
        g_card.late_rename = true;
        CHECK_EQ(rename_to("Wing", k_to[i]), PLANE_ST_OK);
        g_card.late_rename = false;
        list_has(k_to[i]);
        batches_read(k_to[i], 2u);
        CHECK_EQ(under("Planes/Wing") + under("Planes/Tail")
                 + under("Planes/WING"), 4);      /* no note is left */
    }
    card(2u);
    g_card.fail_rename = 1;
    CHECK_EQ(rename_to("Wing", "WING"), PLANE_ST_WRITE);
    list_has("Wing");
    CHECK_EQ(under("Planes/Wing"), 4);
}

/* The new name has a folder with a piece of a first save in it, and each call
 * on the card fails once. */
TEST_CASE(a_rename_into_a_free_folder_fails_whole)
{
    unsigned olds = 0u, news = 0u;
    for (int n = 1; n < 40; ++n) {
        card(2u);
        pcard_dir("Planes/Tail");
        pcard_put("Planes/Tail/plane.new", "rcbench pl", 10u);
        fault(n, false);
        const bool done = rename_to("Wing", "Tail") == PLANE_ST_OK;
        fault_over();
        olds += done ? 0u : 1u;
        news += done ? 1u : 0u;
        CHECK_EQ(ask(PLANE_REQ_READ, done ? "Tail" : "Wing"), PLANE_ST_OK);
        batches_read(done ? "Tail" : "Wing", 2u);
    }
    CHECK(olds > 3u);
    CHECK(news > 3u);
}

/* The piece of a deleted plane's folder is empty and goes with a list; one a
 * person has something in stays and is counted. */
TEST_CASE(an_empty_folder_under_a_short_name_goes)
{
    card(1u);
    pcard_dir("Planes/DISCUS~1");
    pcard_dir("Planes/GONE~1");
    pcard_dir("Planes/MINE~1");
    pcard_put("Planes/MINE~1/photo.jpg", "x", 1u);
    pcard_dir("Planes/mine~2");
    list_has("Wing");
    CHECK_EQ(g_done.total, 2);
    CHECK(pcard_find("Planes/DISCUS~1") == NULL);
    CHECK(pcard_find("Planes/GONE~1") == NULL);
    CHECK(pcard_find("Planes/MINE~1") != NULL);
    CHECK(pcard_find("Planes/mine~2") != NULL);
}

/* DISCUS~1 with a plane's files and the note of a rename needs nothing of a
 * person while the new name leads to the same files.  After a repair of the
 * card it can be the only one, and then it is counted. */
TEST_CASE(a_short_name_with_the_only_files_is_counted)
{
    static const char *const k_new[] = {
        "Wing\nTail\n", NULL, "Wing\nNext\n", "Sail\nTail\n", "",
    };
    for (size_t i = 0u; i < sizeof(k_new) / sizeof(k_new[0]); ++i) {
        const plane_t p = fresh(PLANE_DELTA);
        const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
        card(0u);
        pcard_dir("Planes/WING~1");
        pcard_put("Planes/WING~1/plane.csv", g_text, n);
        pcard_put("Planes/WING~1/plane.ren", "Wing\nTail\n", 10u);
        pcard_dir("Planes/Tail");
        if (k_new[i] != NULL) {
            pcard_put("Planes/Tail/plane.ren", k_new[i], strlen(k_new[i]));
        }
        CHECK_EQ(ask(PLANE_REQ_LIST, ""), PLANE_ST_OK);
        CHECK_EQ(g_done.total, (i == 0u) ? 0 : 1);
        CHECK(pcard_find("Planes/WING~1/plane.csv") != NULL);
        CHECK(pcard_find("Planes/WING~1/plane.ren") != NULL);
    }
    /* A note that names its own folder, or none, is no other place. */
    card(0u);
    pcard_dir("Planes/WING~1");
    pcard_put("Planes/WING~1/plane.ren", "Wing\nWING~1\n", 12u);
    pcard_dir("Planes/SAIL~1");
    pcard_put("Planes/SAIL~1/plane.ren", "", 0u);
    list_has("Wing");
    CHECK_EQ(g_done.total, 2);
}

/* A folder's name that leads to the card's root: "Planes" is in it. */
TEST_CASE(nothing_is_done_in_the_cards_root)
{
    static const char *const k_file[] = {
        "plane.csv", "plane.del", "plane.ren", "batch_001.csv",
    };
    for (unsigned with = 0u; with < 2u; ++with) {
        card(1u);
        pcard_dir("Planes/Wing/Planes");
        pcard_put("Planes/Wing/plane.ren", "A\nB\n", 4u);
        pcard_put("Planes/Wing/plane.del", "", 0u);
        if (with == 0u) {
            pcard_find("Planes/Wing/plane.csv")->used = false;
        }
        const unsigned before = under("Planes/Wing");
        list_has((with == 0u) ? NULL : "Wing");
        const plane_st_t want = (with == 0u) ? PLANE_ST_MISSING
                                             : PLANE_ST_DAMAGED;
        CHECK_EQ(ask(PLANE_REQ_SWEEP, "Wing"), PLANE_ST_DAMAGED);
        CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_DAMAGED);
        CHECK_EQ(rename_to("Wing", "Tail"), want);
        CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_DAMAGED);
        for (int batch = 0; batch < 2; ++batch) {
            const plane_t p = fresh(PLANE_DELTA);
            plane_req_t q = request(batch == 0 ? PLANE_REQ_SAVE
                                               : PLANE_REQ_BATCH_SAVE, "Wing");
            q.force = true;
            q.batch = 1u;
            q.len = plane_file_format(&p, g_text, sizeof(g_text));
            CHECK_EQ(run(&q), PLANE_ST_DAMAGED);
        }
        CHECK_EQ(under("Planes/Wing"), before);
        for (size_t i = with == 0u ? 1u : 0u; i < 4u; ++i) {
            char path[40];
            (void)snprintf(path, sizeof(path), "Planes/Wing/%s", k_file[i]);
            CHECK(pcard_find(path) != NULL);
        }
    }
}

/* A piece of plane.new beside plane.csv, what a cut save leaves: the piece
 * goes first, so a cut never leaves it as the plane. */
TEST_CASE(a_cut_deletion_leaves_no_piece_as_the_plane)
{
    unsigned olds = 0u, news = 0u;
    for (int n = 1; n < 40; ++n) {
        card(1u);
        pcard_put("Planes/Wing/plane.new", "rcbench pl", 10u);
        fault(n, true);
        (void)ask(PLANE_REQ_DELETE, "Wing");
        fault_over();
        const bool there = pcard_find("Planes/Wing/plane.csv") != NULL;
        olds += there ? 1u : 0u;
        news += there ? 0u : 1u;
        list_has(there ? "Wing" : NULL);
    }
    CHECK(olds > 2u);
    CHECK(news > 2u);
}

/* plane.del beside plane.csv or plane.new: a deletion that did not get there,
 * or a plane put back from a backup.  It is whole, and nothing of it goes. */
TEST_CASE(a_plane_put_back_is_safe_from_an_old_mark)
{
    for (int kind = 0; kind < 6; ++kind) {
        card(BATCHES);
        CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_OK);
        CHECK(!g_done.end);
        CHECK(pcard_find("Planes/Wing/plane.del") != NULL);
        const plane_t p = fresh(PLANE_DELTA);
        const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
        pcard_put((kind & 1) != 0 ? "Planes/Wing/plane.new"
                                  : "Planes/Wing/plane.csv", g_text, n);
        for (unsigned i = 1u; i <= BATCHES; ++i) {
            char text[24];
            (void)snprintf(text, sizeof(text), "batch %u", i);
            pcard_put(batch_of("Wing", i), text, strlen(text));
        }
        plane_req_t q = request(PLANE_REQ_SAVE, "Wing");
        q.force = true;
        q.len = n;
        switch (kind / 2) {
        case 0:
            list_has("Wing");
            CHECK(pcard_find("Planes/Wing/plane.del") == NULL);
            break;
        case 1:
            CHECK_EQ(run(&q), PLANE_ST_OK);
            break;
        default:
            CHECK_EQ(ask(PLANE_REQ_SWEEP, "Wing"), PLANE_ST_OK);
            CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_EXISTS);
            break;
        }
        list_has("Wing");
        batches_read("Wing", BATCHES);
    }
}

/* A file that is read-only: the others go, the plane is deleted, and the
 * answer says that something is left. */
TEST_CASE(a_file_that_does_not_go_is_said)
{
    card(BATCHES);
    pcard_find(batch_of("Wing", 3u))->locked = true;
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_OK);
    plane_st_t st = PLANE_ST_OK;
    for (int i = 0; i < 20 && !g_done.end; ++i) {
        st = ask(PLANE_REQ_SWEEP, "Wing");
    }
    CHECK_EQ(st, PLANE_ST_LEFT);
    CHECK(g_done.end);
    CHECK_EQ(under("Planes/Wing/"), 2);         /* it and the mark */
    list_has(NULL);
    CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_LEFT);
    pcard_find(batch_of("Wing", 3u))->locked = false;
    list_has(NULL);
    CHECK_EQ(under("Planes/Wing"), 0);
    /* plane.csv itself read-only: the plane is as it was. */
    card(2u);
    pcard_find("Planes/Wing/plane.csv")->locked = true;
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_DENIED);
    CHECK(pcard_find("Planes/Wing/plane.del") == NULL);
    list_has("Wing");
    batches_read("Wing", 2u);
}

/* What a cut leaves of a batch's file is listed by its short name. */
TEST_CASE(a_piece_of_a_batch_goes_along)
{
    static const struct {
        const char *name;
        bool        ours;
    } k[] = {
        { "BATCH_~1.CSV", true },  { "BAT~E77D.CSV", true },
        { "BATC~12B.NEW", true },  { "BATCH_~G.CSV", false },
        { "BATCH_~1.TXT", false }, { "MATCH_~1.CSV", false },
        { "batch_~1.csv", false }, { "BATCH_00.CSV", false },
        { "BATCHES1.CSV", false }, { "~E77D123.CSV", false },
        { "BAT~12F4.CSV", true },  { "BA~12F45.CSV", false },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        char path[48];
        card(1u);
        (void)snprintf(path, sizeof(path), "Planes/Wing/%s", k[i].name);
        pcard_put(path, "x", 1u);
        CHECK_EQ(delete_all("Wing"), PLANE_ST_OK);
        CHECK_EQ(pcard_find(path) == NULL, k[i].ours);
    }
}

/* A piece of a note, and one of other names, are no rename. */
TEST_CASE(a_note_that_fits_no_rename_goes)
{
    static const char *const k_note[] = {
        "", "Wing", "Wing\n", "\nTail\n", "Wing\nTail", "Wing\nOther\n",
        "A\nB\n",
    };
    for (size_t i = 0u; i < sizeof(k_note) / sizeof(k_note[0]); ++i) {
        card(1u);
        pcard_put("Planes/Wing/plane.ren", k_note[i], strlen(k_note[i]));
        list_has("Wing");
        CHECK(pcard_find("Planes/Wing/plane.ren") == NULL);
    }
    /* A card that takes nothing keeps it and lists the plane all the same. */
    card(1u);
    pcard_put("Planes/Wing/plane.ren", "Wing\nTail\n", 10u);
    g_card.deny = true;
    list_has("Wing");
}

/* A save into the remains of a deleted plane: its files are the new plane's
 * and go with no list. */
TEST_CASE(a_save_into_a_deleted_planes_folder_stays)
{
    for (int kind = 0; kind < 3; ++kind) {
        card(BATCHES);
        CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_OK);
        CHECK(!g_done.end);
        const plane_t p = fresh(PLANE_DELTA);
        plane_req_t q = request(PLANE_REQ_SAVE, "Wing");
        q.fresh = kind == 0;
        if (kind == 2) {
            q.op = (uint8_t)PLANE_REQ_BATCH_SAVE;
            q.batch = 7u;
            q.fresh = true;
        }
        q.len = plane_file_format(&p, g_text, sizeof(g_text));
        CHECK_EQ(run(&q), PLANE_ST_MORE);       /* 16 files a request */
        CHECK_EQ(under("Planes/Wing/"),
                 BATCHES + 1u - 2u * PLANE_SWEEP_FILES);
        q.len = plane_file_format(&p, g_text, sizeof(g_text));
        CHECK_EQ(run_on(&q, q.len), PLANE_ST_OK);
        CHECK_EQ(under("Planes/Wing/"), 1);
        list_has((kind == 2) ? NULL : "Wing");
        CHECK_EQ(under("Planes/Wing/"), 1);
        CHECK_EQ(ask(PLANE_REQ_SWEEP, "Wing"), PLANE_ST_OK);
        CHECK_EQ(under("Planes/Wing/"), 1);
    }
    /* Remains that do not go hold the save back. */
    card(BATCHES);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_OK);
    const plane_t p = fresh(PLANE_DELTA);
    plane_req_t q = request(PLANE_REQ_SAVE, "Wing");
    q.fresh = true;
    q.len = plane_file_format(&p, g_text, sizeof(g_text));
    g_card.deny = true;
    CHECK_EQ(run(&q), PLANE_ST_LEFT);
    CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_LEFT);
}

int main(void)
{
    RUN(a_renamed_plane_keeps_its_file_and_its_batches);
    RUN(a_rename_takes_no_name_in_use);
    RUN(a_deleted_plane_takes_its_batches_and_nothing_else);
    RUN(a_plane_that_is_not_the_one_read_is_kept);
    RUN(a_full_and_a_protected_card);
    RUN(a_rename_cut_at_any_call_leaves_one_whole_plane);
    RUN(a_deletion_cut_at_any_call_leaves_the_plane_or_none);
    RUN(a_folder_under_two_names_is_one_plane);
    RUN(one_name_in_two_cases_is_one_plane);
    RUN(a_rename_done_with_an_error_is_done);
    RUN(a_rename_into_a_free_folder_fails_whole);
    RUN(an_empty_folder_under_a_short_name_goes);
    RUN(a_short_name_with_the_only_files_is_counted);
    RUN(nothing_is_done_in_the_cards_root);
    RUN(a_cut_deletion_leaves_no_piece_as_the_plane);
    RUN(a_plane_put_back_is_safe_from_an_old_mark);
    RUN(a_file_that_does_not_go_is_said);
    RUN(a_piece_of_a_batch_goes_along);
    RUN(a_note_that_fits_no_rename_goes);
    RUN(a_save_into_a_deleted_planes_folder_stays);
    return test_summary("plane_store_move");
}
