/*
 * The planes on the card (plane_store.h): the list with a damaged file and
 * an empty folder in it, a save's steps with a failure at each of them, a
 * card pulled out at every call, a full and a write-protected card, names
 * that differ in case only, a file changed by another hand, and the servo
 * ids by serial.  The card is plane_card_rig.h's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "plane_card_rig.h"
#include "plane_rig.h"

#include "fm_crc.h"

static char g_text[PLANE_FILE_MAX + 1u];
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

/* A save of a plane of @p type under @p name. */
static plane_req_t save_of(plane_type_t type, const char *name)
{
    const plane_t p = fresh(type);
    plane_req_t q = request(PLANE_REQ_SAVE, name);
    q.len = plane_file_format(&p, g_text, sizeof(g_text));
    return q;
}

/* Which type the card's file of a plane reads as; PLANE_TYPE_COUNT for one
 * that does not read whole. */
static plane_type_t type_on_card(const char *name)
{
    static plane_t p, work;
    const plane_req_t q = request(PLANE_REQ_READ, name);
    if (run(&q) != PLANE_ST_OK
        || plane_file_parse(g_text, g_done.len, &p, &work).err
               != PLANE_FILE_OK) {
        return PLANE_TYPE_COUNT;
    }
    return (plane_type_t)p.type;
}

TEST_CASE(a_missing_part_of_the_call_is_refused)
{
    pcard_fresh();
    const plane_req_t q = request(PLANE_REQ_LIST, "");
    plane_store_run(NULL, &q, g_text, sizeof(g_text), &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_ARG);
    plane_store_run(&k_card_io, NULL, g_text, sizeof(g_text), &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_ARG);
    plane_store_run(&k_card_io, &q, NULL, sizeof(g_text), &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_ARG);
    plane_store_run(&k_card_io, &q, g_text, PLANE_FILE_MAX, &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_ARG);
    plane_store_run(&k_card_io, &q, g_text, sizeof(g_text), NULL);
    plane_io_t part = k_card_io;
    part.make_dir = NULL;
    plane_store_run(&part, &q, g_text, sizeof(g_text), &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_ARG);
    const plane_req_t none = request(PLANE_REQ_NONE, "");
    CHECK_EQ(run(&none), PLANE_ST_ARG);
    const plane_req_t bad = request(PLANE_REQ_READ, "a/b");
    CHECK_EQ(run(&bad), PLANE_ST_ARG);
    plane_req_t s = save_of(PLANE_DELTA, "a/b");
    CHECK_EQ(run(&s), PLANE_ST_ARG);
    s = save_of(PLANE_DELTA, "A");
    s.len = 0u;
    CHECK_EQ(run(&s), PLANE_ST_ARG);
}

TEST_CASE(the_list_is_by_name_and_names_a_damaged_file)
{
    pcard_fresh();
    plane_t p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_node(&p, ADDR, "RSN9"), PLANE_OK);
    pcard_plane("zephyr", &p);
    p = fresh(PLANE_DELTA);
    pcard_plane("Bee", &p);
    pcard_plane("ant", &p);
    pcard_dir("Planes/Broken");
    pcard_put("Planes/Broken/plane.csv", "no plane", 8u);
    pcard_dir("Planes/Empty");
    pcard_put("Planes/note.txt", "x", 1u);
    const plane_req_t q = request(PLANE_REQ_LIST, "");
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(g_done.count, 4);
    CHECK_EQ(g_done.total, 4);
    CHECK_STR_EQ(g_done.plane[0].name, "ant");
    CHECK_STR_EQ(g_done.plane[1].name, "Bee");
    CHECK_STR_EQ(g_done.plane[2].name, "Broken");
    CHECK_EQ(g_done.plane[2].err, PLANE_FILE_ERR_NOT_PLANE);
    CHECK_EQ(g_done.plane[2].line, 1);
    CHECK_STR_EQ(g_done.plane[3].name, "zephyr");
    CHECK_EQ(g_done.plane[3].type, PLANE_GLIDER);
    CHECK_EQ(g_done.plane[3].positions, 6);
    CHECK_EQ(g_done.plane[3].servos, 1);
    CHECK(g_done.plane[3].on_node);
    CHECK_STR_EQ(g_done.plane[3].node, "RSN9");
    g_card.fail_read = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(g_done.plane[0].err, PLANE_FILE_ERR_ARG);
    g_card.fail_read = false;
    g_card.fail_walk = true;
    CHECK_EQ(run(&q), PLANE_ST_READ);
    CHECK_EQ(g_done.count, 0);
    pcard_fresh();
    CHECK_EQ(run(&q), PLANE_ST_OK);          /* a card without the folder */
    CHECK_EQ(g_done.count, 0);
}

TEST_CASE(a_list_past_its_room_keeps_the_first_and_counts_all)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_SERVOS);
    char name[16];
    for (unsigned i = 0u; i < PLANE_LIST_MAX + 3u; ++i) {
        (void)snprintf(name, sizeof(name), "P%03u", PLANE_LIST_MAX + 2u - i);
        pcard_plane(name, &p);
    }
    const plane_req_t q = request(PLANE_REQ_LIST, "");
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(g_done.count, PLANE_LIST_MAX);
    CHECK_EQ(g_done.total, PLANE_LIST_MAX + 3u);
    CHECK_STR_EQ(g_done.plane[0].name, "P000");
    CHECK_STR_EQ(g_done.plane[PLANE_LIST_MAX - 1u].name, "P047");
}

TEST_CASE(a_new_plane_makes_its_folder_and_takes_no_name_in_use)
{
    pcard_fresh();
    plane_req_t q = save_of(PLANE_DELTA, "Wing");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(g_done.crc, fm_crc32(0u, g_text, q.len));
    CHECK(pcard_find("Planes/Wing/plane.csv") != NULL);
    CHECK(pcard_find("Planes/Wing/plane.new") == NULL);
    q = save_of(PLANE_GLIDER, "WING");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_EXISTS);
    CHECK_EQ(type_on_card("Wing"), PLANE_DELTA);
    pcard_dir("Planes/Left");           /* as a save cut short leaves it */
    q = save_of(PLANE_GLIDER, "left");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    g_card.fail_walk = true;
    q = save_of(PLANE_GLIDER, "Other");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_READ);
}

TEST_CASE(a_file_changed_since_is_not_written_over)
{
    pcard_fresh();
    plane_req_t q = save_of(PLANE_DELTA, "Wing");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    const uint32_t crc = g_done.crc;
    q = save_of(PLANE_GLIDER, "Wing");
    q.crc = crc;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(type_on_card("Wing"), PLANE_GLIDER);
    q = save_of(PLANE_MOTOR, "Wing");
    q.crc = crc;                        /* the file is the glider's now */
    CHECK_EQ(run(&q), PLANE_ST_CHANGED);
    CHECK_EQ(type_on_card("Wing"), PLANE_GLIDER);
    q = save_of(PLANE_MOTOR, "Wing");
    q.force = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(type_on_card("Wing"), PLANE_MOTOR);
    pcard_fresh();                      /* another card: it goes there */
    q = save_of(PLANE_MOTOR, "Wing");
    q.crc = crc;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    g_card.fail_read = true;
    CHECK_EQ(run(&q), PLANE_ST_READ);
}

TEST_CASE(a_full_and_a_protected_card_keep_the_old_file)
{
    pcard_fresh();
    plane_req_t q = save_of(PLANE_DELTA, "Wing");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    q = save_of(PLANE_GLIDER, "Wing");
    q.force = true;
    g_card.room = pcard_used() + 100u;
    CHECK_EQ(run(&q), PLANE_ST_FULL);
    CHECK(pcard_find("Planes/Wing/plane.new") == NULL);
    CHECK_EQ(type_on_card("Wing"), PLANE_DELTA);
    g_card.room = 1u << 20;
    g_card.deny = true;
    q = save_of(PLANE_GLIDER, "Wing");
    q.force = true;
    CHECK_EQ(run(&q), PLANE_ST_DENIED);
    CHECK_EQ(type_on_card("Wing"), PLANE_DELTA);
}

/* The card gone at the nth call: the plane on it is the old one or the new
 * one, whole, at every n; and a save after it works. */
TEST_CASE(a_card_pulled_at_any_call_holds_one_whole_plane)
{
    bool was_new = false;
    for (int n = 1; n < 40; ++n) {
        pcard_fresh();
        plane_req_t q = save_of(PLANE_DELTA, "Wing");
        q.fresh = true;
        CHECK_EQ(run(&q), PLANE_ST_OK);
        q = save_of(PLANE_GLIDER, "Wing");
        q.crc = g_done.crc;
        g_card.pull_after = n;
        const plane_st_t st = run(&q);
        CHECK(st == PLANE_ST_OK || st == PLANE_ST_NO_CARD);
        g_card.mounted = true;
        g_card.pull_after = 0;
        const plane_type_t t = type_on_card("Wing");
        CHECK(t == PLANE_DELTA || t == PLANE_GLIDER);
        CHECK(st != PLANE_ST_OK || t == PLANE_GLIDER);
        const plane_req_t list = request(PLANE_REQ_LIST, "");
        CHECK_EQ(run(&list), PLANE_ST_OK);
        CHECK_EQ(g_done.count, 1);
        CHECK_EQ(g_done.plane[0].err, PLANE_FILE_OK);
        q = save_of(PLANE_MOTOR, "Wing");
        q.force = true;
        CHECK_EQ(run(&q), PLANE_ST_OK);
        CHECK_EQ(type_on_card("Wing"), PLANE_MOTOR);
        was_new = was_new || t == PLANE_GLIDER;
    }
    CHECK(was_new);
}

/* The last rename fails: plane.new alone is the plane, and a save that finds
 * the card full then leaves it. */
TEST_CASE(a_plane_under_its_first_name_only_is_kept)
{
    pcard_fresh();
    plane_req_t q = save_of(PLANE_DELTA, "Wing");
    q.fresh = true;
    CHECK_EQ(run(&q), PLANE_ST_OK);
    q = save_of(PLANE_GLIDER, "Wing");
    q.force = true;
    g_card.fail_rename = 1;
    CHECK_EQ(run(&q), PLANE_ST_WRITE);
    CHECK(pcard_find("Planes/Wing/plane.csv") == NULL);
    CHECK_EQ(type_on_card("Wing"), PLANE_GLIDER);
    q = save_of(PLANE_MOTOR, "Wing");
    q.force = true;
    g_card.room = pcard_used() + 10u;
    CHECK_EQ(run(&q), PLANE_ST_FULL);
    CHECK_EQ(type_on_card("Wing"), PLANE_GLIDER);
}

TEST_CASE(the_servo_ids_are_by_serial_and_counted)
{
    pcard_fresh();
    char path[48];
    pcard_dir("Servos/notes");
    pcard_put("Servos/KST_X10-00001", "a file", 6u);
    for (unsigned i = 0u; i < PLANE_SERVOS_MAX + 2u; ++i) {
        (void)snprintf(path, sizeof(path), "Servos/%s",
                       id_of((i * 37u) % (PLANE_SERVOS_MAX + 2u) + 5u));
        pcard_dir(path);
    }
    const plane_req_t q = request(PLANE_REQ_SERVOS, "");
    CHECK_EQ(run(&q), PLANE_ST_OK);
    CHECK_EQ(g_done.count, PLANE_SERVOS_MAX);
    CHECK_EQ(g_done.total, PLANE_SERVOS_MAX + 2u);
    CHECK_STR_EQ(g_done.servo[0], id_of(PLANE_SERVOS_MAX + 6u));
    CHECK_STR_EQ(g_done.servo[PLANE_SERVOS_MAX - 1u], id_of(7u));
    g_card.fail_walk = true;
    CHECK_EQ(run(&q), PLANE_ST_READ);
    g_card.mounted = false;
    CHECK_EQ(run(&q), PLANE_ST_NO_CARD);
}

int main(void)
{
    RUN(a_missing_part_of_the_call_is_refused);
    RUN(the_list_is_by_name_and_names_a_damaged_file);
    RUN(a_list_past_its_room_keeps_the_first_and_counts_all);
    RUN(a_new_plane_makes_its_folder_and_takes_no_name_in_use);
    RUN(a_file_changed_since_is_not_written_over);
    RUN(a_full_and_a_protected_card_keep_the_old_file);
    RUN(a_card_pulled_at_any_call_holds_one_whole_plane);
    RUN(a_plane_under_its_first_name_only_is_kept);
    RUN(the_servo_ids_are_by_serial_and_counted);
    return test_summary("plane_store");
}
