/*
 * A plane renamed and deleted on the card (plane_store.h): what goes along
 * and what stays, the names refused, a full and a write-protected card, and
 * for each call on the card one that fails and one at which the card is
 * pulled out: the list then has the old plane or the new state, whole.  Then
 * a folder left under two names, and a save into the remains of a deleted
 * plane.  The card is plane_card_rig.h's.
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
    /* A person's own files stay, and their folder with them. */
    card(2u);
    pcard_put("Planes/Wing/photo.jpg", "x", 1u);
    pcard_put("Planes/Wing/batch_0x1.csv", "x", 1u);
    pcard_dir("Planes/Wing/batch_003.csv");
    CHECK_EQ(delete_all("Wing"), PLANE_ST_OK);
    CHECK_EQ(under("Planes/Wing"), 4);
    list_has(NULL);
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
            CHECK(st != PLANE_ST_OK || done);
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
            CHECK(there == (st != PLANE_ST_OK));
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
TEST_CASE(a_folder_under_two_names_is_one_plane)
{
    card(2u);
    g_card.cut_rename = true;
    CHECK_EQ(rename_to("Wing", "Tail"), PLANE_ST_NO_CARD);
    g_card.cut_rename = false;
    g_card.mounted = true;
    CHECK(pcard_find("Planes/Wing/plane.csv") != NULL);
    for (int i = 0; i < 2; ++i) {
        list_has("Tail");
    }
    batches_read("Tail", 2u);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Tail"), PLANE_ST_TWICE);
    CHECK_EQ(ask(PLANE_REQ_DELETE, "Wing"), PLANE_ST_TWICE);
    CHECK_EQ(rename_to("Tail", "Next"), PLANE_ST_TWICE);
    CHECK_EQ(rename_to("Wing", "Next"), PLANE_ST_TWICE);
    CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_EXISTS);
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
        CHECK_EQ(run(&q), PLANE_ST_OK);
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
    CHECK_EQ(run(&q), PLANE_ST_DENIED);
    CHECK_EQ(rename_to("Other", "Wing"), PLANE_ST_DENIED);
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
    RUN(a_note_that_fits_no_rename_goes);
    RUN(a_save_into_a_deleted_planes_folder_stays);
    return test_summary("plane_store_move");
}
