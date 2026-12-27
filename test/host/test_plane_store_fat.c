/**
 * @file
 * @brief A plane renamed and deleted on FatFs itself (plane_store.h), the power
 *         gone after each sector write: plane_fat_rig.h.
 *
 * FatFs takes an entry with a long name out from its first sector to its last,
 * which the card in memory of test_plane_store_move.c does not show.  Folders
 * before the plane move its entries over the ends of the sectors.
 *
 *
 * Built where IDF_PATH names an ESP-IDF with FatFs's source.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "plane_fat_rig.h"
#include "plane_rig.h"

#include "plane_batch_file.h"

#define PLACES 17u          /* entries of a sector, and one more */

static char g_text[PLANE_STORE_BUF];
static plane_done_t g_done;

static plane_st_t ask(plane_req_op_t op, const char *name, const char *to)
{
    plane_req_t q;
    memset(&q, 0, sizeof(q));
    q.op = (uint8_t)op;
    q.force = true;
    (void)snprintf(q.name, sizeof(q.name), "%s", name);
    (void)snprintf(q.to, sizeof(q.to), "%s", to);
    plane_store_run(&k_fat_io, &q, g_text, sizeof(g_text), &g_done);
    return (plane_st_t)g_done.result;
}

static plane_st_t delete_all(const char *name)
{
    const plane_st_t st = ask(PLANE_REQ_DELETE, name, "");
    for (int i = 0; st == PLANE_ST_OK && !g_done.end && i < 20; ++i) {
        (void)ask(PLANE_REQ_SWEEP, name, "");
    }
    return st;
}

static const char *batch_of(const char *name, unsigned number)
{
    static char path[PLANE_BATCH_PATH_SIZE];
    CHECK_EQ(plane_batch_path(path, sizeof(path), name, number), FM_NAME_OK);
    return path;
}

/* The plane @p name with its batches behind @p before folders. */
static void card(const char *name, unsigned before, unsigned batches)
{
    char path[PLANE_PATH_SIZE];
    fat_fresh();
    CHECK_EQ(f_mkdir("Planes"), FR_OK);
    for (unsigned i = 0u; i < before; ++i) {
        (void)snprintf(path, sizeof(path), "Planes/f%02u", i);
        CHECK_EQ(f_mkdir(path), FR_OK);
    }
    const plane_t p = fresh(PLANE_DELTA);
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
    (void)plane_dir(path, sizeof(path), name);
    CHECK_EQ(f_mkdir(path), FR_OK);
    (void)plane_path(path, sizeof(path), name);
    CHECK_EQ(fat_write(NULL, path, g_text, n), PLANE_IO_OK);
    for (unsigned i = 1u; i <= batches; ++i) {
        CHECK_EQ(fat_write(NULL, batch_of(name, i), "rows", 4u), PLANE_IO_OK);
    }
}

/* The one plane of the list, whole, with every batch; "" for none. */
static const char *listed(unsigned batches)
{
    static char name[FM_NAME_BUF];
    char start[FM_NAME_BUF] = "";
    unsigned n = 0u;
    name[0] = '\0';
    for (int i = 0; i < 9; ++i) {
        CHECK_EQ(ask(PLANE_REQ_LIST, start, ""), PLANE_ST_OK);
        CHECK_EQ(g_done.total, 0);      /* nothing for a person to rename */
        for (unsigned k = 0u; k < g_done.count; ++k, ++n) {
            CHECK_EQ(g_done.plane[k].err, PLANE_FILE_OK);
            (void)snprintf(name, sizeof(name), "%s", g_done.plane[k].name);
        }
        if (g_done.end) {
            break;
        }
        (void)snprintf(start, sizeof(start), "%s", g_done.name);
    }
    CHECK(n <= 1u);
    for (unsigned i = 1u; n == 1u && i <= batches; ++i) {
        char buf[8];
        CHECK_EQ(fat_read(NULL, batch_of(name, i), buf, sizeof(buf)), 4);
    }
    return name;
}

/* Files of planes under `Planes`, by the disk. */
static unsigned files_left(void)
{
    unsigned n = 0u;
    FF_DIR d;
    FILINFO i;
    CHECK_EQ(f_opendir(&d, "Planes"), FR_OK);
    while (f_readdir(&d, &i) == FR_OK && i.fname[0] != '\0') {
        FF_DIR in;
        char path[300];
        (void)snprintf(path, sizeof(path), "Planes/%s", i.fname);
        CHECK_EQ(f_opendir(&in, path), FR_OK);
        while (f_readdir(&in, &i) == FR_OK && i.fname[0] != '\0') {
            ++n;
        }
        (void)f_closedir(&in);
    }
    (void)f_closedir(&d);
    return n;
}

/* A rename cut after each sector write: one plane, whole, under one of the
 * two names.  Where the folder has both, no DELETE and no other RENAME
 * touches it; else both work and leave nothing broken. */
static void rename_cuts(const char *from, const char *to)
{
    unsigned twice = 0u, olds = 0u, news = 0u;
    for (unsigned before = 0u; before < PLACES; ++before) {
        bool over = false;
        for (int n = 0; !over && n < 60; ++n) {
            card(from, before, 2u);
            g_cut = n;
            const plane_st_t st = ask(PLANE_REQ_RENAME, from, to);
            over = g_power;
            CHECK(!over || st == PLANE_ST_OK);
            fat_mount();
            char now[FM_NAME_BUF];
            (void)snprintf(now, sizeof(now), "%s", listed(2u));
            const bool done = strcmp(now, to) == 0;
            CHECK(done || strcmp(now, from) == 0);
            olds += done ? 0u : 1u;
            news += done ? 1u : 0u;
            CHECK(strcmp(listed(2u), now) == 0);
            const fat_check_t k = fat_check();
            CHECK_EQ(k.broken, 0);
            const plane_st_t gone = delete_all(now);
            CHECK_EQ(gone, (k.shared > 0u) ? PLANE_ST_TWICE : PLANE_ST_OK);
            if (k.shared > 0u) {
                ++twice;
                CHECK_EQ(ask(PLANE_REQ_RENAME, now, "Next"), PLANE_ST_TWICE);
                CHECK(strcmp(listed(2u), now) == 0);
            } else {
                CHECK_STR_EQ(listed(0u), "");
                CHECK_EQ(files_left(), 0);
            }
            CHECK_EQ(fat_check().broken, 0);
        }
        CHECK(over);
    }
    CHECK(olds > 0u);
    CHECK(news > 0u);
    CHECK(twice > 0u);
}

TEST_CASE(a_rename_cut_at_any_sector_keeps_one_whole_plane)
{
    rename_cuts("Discus 2000 with a name", "Another name of it");
    rename_cuts("Discus", "Zephyr");
    rename_cuts("Discus 2000 with a name", "DISCUS 2000 With A Name");
}

/* The new name of a cut rename after a repair of the card: it leads to the
 * card's root, and the old one, whole or DISCUS~1, has the plane. */
TEST_CASE(a_repaired_name_that_leads_to_the_root_is_left_alone)
{
    static const char k_from[] = "Discus 2000 with a name";
    static const char k_to[] = "Another name of it";
    static const char *const k_root[] = {
        "plane.csv", "plane.del", "plane.ren", "batch_001.csv",
    };
    unsigned whole = 0u, brief = 0u;
    for (unsigned before = 0u; before < PLACES; ++before) {
        for (int n = 0; n < 60; ++n) {
            card(k_from, before, 2u);
            g_cut = n;
            (void)ask(PLANE_REQ_RENAME, k_from, k_to);
            if (g_power) {
                break;
            }
            fat_mount();
            if (fat_check().shared == 0u) {
                continue;
            }
            CHECK(fat_empty("ANOTHE~1   "));
            fat_mount();
            CHECK_EQ(ask(PLANE_REQ_LIST, "", ""), PLANE_ST_OK);
            if (g_done.count == 1u) {
                ++whole;
                CHECK_EQ(g_done.total, 0);
                CHECK_STR_EQ(g_done.plane[0].name, k_from);
            } else {
                ++brief;            /* DISCUS~1: a person has to rename it */
                CHECK_EQ(g_done.count, 0);
                CHECK_EQ(g_done.total, 1);
                CHECK_EQ(f_rename("Planes/DISCUS~1", "Planes/Discus"), FR_OK);
                CHECK_EQ(ask(PLANE_REQ_LIST, "", ""), PLANE_ST_OK);
                CHECK_EQ(g_done.total, 0);
                CHECK_STR_EQ(g_done.plane[0].name, "Discus");
            }
            for (size_t i = 0u; i < 4u; ++i) {
                CHECK_EQ(fat_write(NULL, k_root[i], g_text, 9u), PLANE_IO_OK);
            }
            CHECK_EQ(ask(PLANE_REQ_SWEEP, k_to, ""), PLANE_ST_DAMAGED);
            CHECK_EQ(ask(PLANE_REQ_DELETE, k_to, ""), PLANE_ST_DAMAGED);
            CHECK_EQ(ask(PLANE_REQ_RENAME, k_to, "Next"), PLANE_ST_DAMAGED);
            CHECK_EQ(ask(PLANE_REQ_LIST, "", ""), PLANE_ST_OK);
            CHECK_EQ(f_unlink(k_root[0]), FR_OK);
            CHECK_EQ(ask(PLANE_REQ_LIST, "", ""), PLANE_ST_OK);
            for (size_t i = 1u; i < 4u; ++i) {
                CHECK_EQ(f_stat(k_root[i], NULL), FR_OK);
            }
            CHECK_EQ(fat_check().broken, 0);
        }
    }
    CHECK(whole > 0u);
    CHECK(brief > 0u);
}

/* A deletion and its sweeps cut after each sector write: the plane with every
 * batch, or none; the lists after it take the rest, and a plane put back into
 * what is left stays whole. */
TEST_CASE(a_deletion_cut_at_any_sector_leaves_the_plane_or_none)
{
    static const char k_name[] = "Discus 2000 with a name";
    unsigned olds = 0u, news = 0u;
    for (unsigned before = 0u; before < PLACES; before += 3u) {
        bool over = false;
        for (int n = 0; !over && n < 400; ++n) {
            card(k_name, before, 20u);
            g_cut = n;
            (void)delete_all(k_name);
            over = g_power;
            fat_mount();
            CHECK_EQ(fat_check().broken, 0);
            char byte;
            char path[PLANE_PATH_SIZE];
            (void)plane_path(path, sizeof(path), k_name);
            const bool there = fat_read(NULL, path, &byte, 1u) == 1;
            const bool back = !there && (n & 1) != 0;
            if (!back) {            /* else before any list has swept */
                CHECK_STR_EQ(listed(20u), there ? k_name : "");
            }
            olds += there ? 1u : 0u;
            news += there ? 0u : 1u;
            CHECK(!there || !over);
            CHECK_EQ(fat_check().shared, 0);
            if (back) {
                const plane_t p = fresh(PLANE_DELTA);
                const size_t len = plane_file_format(&p, g_text,
                                                     sizeof(g_text));
                (void)plane_dir(path, sizeof(path), k_name);
                CHECK_EQ(fat_make_dir(NULL, path), PLANE_IO_OK);
                (void)plane_path(path, sizeof(path), k_name);
                CHECK_EQ(fat_write(NULL, path, g_text, len), PLANE_IO_OK);
                CHECK_EQ(fat_write(NULL, batch_of(k_name, 1u), "rows", 4u),
                         PLANE_IO_OK);
                if ((n & 2) != 0) {
                    CHECK_EQ(ask(PLANE_REQ_SWEEP, k_name, ""), PLANE_ST_OK);
                }
                CHECK_STR_EQ(listed(1u), k_name);
                CHECK_STR_EQ(listed(1u), k_name);
            } else {
                const plane_st_t st = delete_all(k_name);
                CHECK(st == PLANE_ST_OK
                      || (!there && st == PLANE_ST_MISSING));
                (void)listed(0u);
                CHECK_STR_EQ(listed(0u), "");
                CHECK_EQ(files_left(), 0);
            }
            CHECK_EQ(fat_check().broken, 0);
        }
        CHECK(over);
    }
    CHECK(olds > 0u);
    CHECK(news > 0u);
}

int main(void)
{
    RUN(a_rename_cut_at_any_sector_keeps_one_whole_plane);
    RUN(a_repaired_name_that_leads_to_the_root_is_left_alone);
    RUN(a_deletion_cut_at_any_sector_leaves_the_plane_or_none);
    return test_summary("plane_store_fat");
}
