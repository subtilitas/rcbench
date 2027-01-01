/**
 * @file
 * @brief FORMAT CARD's rules (card_fmt.h) on a card in memory (fm_fake.h):
 *        what is counted and where, the reasons the hold takes no press in
 *        their order, and the work around the format, which keeps the highest
 *        servo id also where the card no longer reads.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "card_fmt.h"
#include "fm_fake.h"

static fk_card_t g_card;
static fm_io_t   g_io;
static char      g_work[CARD_FMT_WORK];
static unsigned  g_asked;       /* times stop() was asked */
static unsigned  g_stop_at;     /* the one it says stop at, 0 never */

// cppcheck-suppress constParameterCallback
static bool stop(void *ctx)
{
    CHECK(ctx == &g_card);
    return ++g_asked == g_stop_at;
}

static void fresh(void)
{
    fk_free(&g_card);
    fk_init(&g_card);
    g_io = fk_io(&g_card);
    g_asked = 0u;
    g_stop_at = 0u;
}

static fm_err_t count(card_fmt_count_t *c)
{
    memset(c, 0xA5, sizeof(*c));
    const fm_err_t e = card_fmt_count(&g_io, g_card.mount, c, g_work,
                                      sizeof(g_work), stop, &g_card);
    CHECK_EQ(g_card.holds, 0);
    return e;
}

/* ------------------------------------------------------------- the count */

TEST_CASE(each_kind_of_file_is_counted_where_it_lies)
{
    fresh();
    fk_file(&g_card, "BENCH/LOGS/MOTOR001.CSV", NULL, 1000u);
    fk_file(&g_card, "USER/LOGS/ATEST001.CSV", NULL, 200u);
    fk_file(&g_card, "USER/LOGS/ATEST001.TXT", NULL, 30u);    /* its report */
    fk_file(&g_card, "Servos/KST_X10-0000A/limit run_001.csv", NULL, 4u);
    fk_file(&g_card, "Servos/HITEC-00009/sweep_001.csv", NULL, 4u);
    fk_dir(&g_card, "Servos/AGF-00002");
    fk_dir(&g_card, "Servos/no id");
    fk_dir(&g_card, "Planes/DISCUS");
    fk_file(&g_card, "Planes/ASW/plane.csv", NULL, 10u);
    fk_file(&g_card, "Planes/ASW/batch/rows.csv", NULL, 10u);
    fk_file(&g_card, "BENCH/KST/CONF/KST001.TXT", NULL, 1u);
    fk_file(&g_card, "bench/hitec/conf/HITEC001.TXT", NULL, 1u);
    fk_file(&g_card, "BENCH/ESCW/CONF/ESC001.TXT", NULL, 1u);
    fk_file(&g_card, "BENCH/YGE/CONF/YGE001-5712.TXT", NULL, 1u);
    fk_file(&g_card, "BENCH/PRINTER/CONF/P12.TXT", NULL, 1u);
    fk_file(&g_card, "BENCH/PRINTER/CONF/P15.TXT", NULL, 1u);
    fk_file(&g_card, "Planes.csv", NULL, 1u);       /* beside the folder */
    fk_file(&g_card, ".csv", NULL, 1u);             /* the walk hides it */
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_OK);
    CHECK_EQ(c.servos, 3u);
    CHECK_EQ(c.planes, 2u);
    CHECK_EQ(c.logs, 5u);
    CHECK_EQ(c.backups, 4u);
    CHECK_EQ(c.printers, 2u);
    CHECK_EQ(c.files, 15u);
    CHECK_EQ(c.bytes, 1265u);
    CHECK_STR_EQ(c.top, "KST_X10-0000A");
    CHECK(!c.partial);
}

TEST_CASE(an_empty_card_counts_nothing)
{
    fresh();
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_OK);
    CHECK_EQ(c.files, 0u);
    CHECK_EQ(c.servos, 0u);
    CHECK_STR_EQ(c.top, "");
    CHECK(!c.partial);
}

TEST_CASE(a_folder_that_does_not_read_leaves_the_rest_counted)
{
    fresh();
    fk_file(&g_card, "A/ONE.CSV", NULL, 1u);
    fk_file(&g_card, "B/TWO.CSV", NULL, 1u);
    g_card.fail_call = FK_WALK;
    g_card.fail_nth = 2;
    g_card.fail_err = FM_ERR_IO;
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_OK);
    CHECK(c.partial);
    CHECK_EQ(c.files, 1u);
}

TEST_CASE(a_card_pulled_or_swapped_ends_the_count)
{
    fresh();
    fk_file(&g_card, "A/ONE.CSV", NULL, 1u);
    g_card.fail_call = FK_WALK;
    g_card.fail_nth = 2;
    g_card.fail_err = FM_ERR_CARD_GONE;
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_ERR_CARD_GONE);
    fresh();
    CHECK_EQ(card_fmt_count(&g_io, g_card.mount + 1u, &c, g_work,
                            sizeof(g_work), stop, &g_card),
             FM_ERR_CARD_GONE);
}

TEST_CASE(a_stop_ends_the_count_before_the_next_folder)
{
    fresh();
    fk_file(&g_card, "A/ONE.CSV", NULL, 1u);
    g_stop_at = 2u;
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_ERR_CANCELLED);
    CHECK_EQ(g_card.calls[FK_WALK], 1);
}

TEST_CASE(more_folders_than_the_room_holds_are_said)
{
    fresh();
    char path[64];
    for (int i = 0; i < 40; ++i) {
        (void)snprintf(path, sizeof(path), "Servos/KST-%05d/a.csv", i);
        fk_file(&g_card, path, NULL, 1u);
    }
    card_fmt_count_t c;
    static char small[FM_PATH_SIZE];
    CHECK_EQ(card_fmt_count(&g_io, g_card.mount, &c, small, sizeof(small),
                            stop, &g_card), FM_OK);
    CHECK(c.partial);
    CHECK_EQ(c.servos, 40u);            /* the walk of `Servos` sees all */
    CHECK_STR_EQ(c.top, "KST-00039");
    CHECK(c.logs > 0u && c.logs < 40u);
    CHECK_EQ(card_fmt_count(&g_io, g_card.mount, &c, small,
                            sizeof(small) - 1u, stop, &g_card), FM_ERR_ARG);
    CHECK_EQ(card_fmt_count(&g_io, g_card.mount, &c, NULL, 0u, stop, &g_card),
             FM_ERR_ARG);
}

/* -------------------------------------------------------------- the rules */

TEST_CASE(each_reason_comes_in_its_order)
{
    /* All at once, then the first taken away each time. */
    card_fmt_busy_t b = { true, true, true, true, true, true, true };
    CHECK_EQ(card_fmt_why(CARD_STATE_NONE, 0u, &b), CARD_FMT_WHY_NO_CARD);
    CHECK_EQ(card_fmt_why(CARD_STATE_UNREADABLE, 0u, &b),
             CARD_FMT_WHY_NO_START);
    bool *const flag[] = { &b.armed, &b.supply, &b.run, &b.programmer,
                           &b.update, &b.job, &b.held };
    for (int i = 0; i < 7; ++i) {
        CHECK_EQ(card_fmt_why(CARD_STATE_MOUNTED, 7u, &b),
                 CARD_FMT_WHY_ARMED + i);
        *flag[i] = false;
    }
    CHECK_EQ(card_fmt_why(CARD_STATE_MOUNTED, 7u, &b), CARD_FMT_WHY_NONE);
    CHECK_EQ(card_fmt_why(CARD_STATE_NO_FAT, 7u, &b), CARD_FMT_WHY_NONE);
    CHECK_EQ(card_fmt_why(CARD_STATE_UNREADABLE, 7u, &b), CARD_FMT_WHY_NONE);
    /* And each alone. */
    for (int i = 0; i < 7; ++i) {
        *flag[i] = true;
        CHECK_EQ(card_fmt_why(CARD_STATE_NO_FAT, 7u, &b),
                 CARD_FMT_WHY_ARMED + i);
        *flag[i] = false;
    }
}

TEST_CASE(the_format_a_size_becomes_and_its_name)
{
    CHECK_STR_EQ(card_fmt_becomes(62333952u), "FAT32");     /* 32GB */
    CHECK_STR_EQ(card_fmt_becomes(CARD_FMT_EXFAT_SECTORS - 1u), "FAT32");
    CHECK_STR_EQ(card_fmt_becomes(CARD_FMT_EXFAT_SECTORS), "exFAT");
    CHECK_STR_EQ(card_fmt_becomes(0xFFFFFFFFu), "exFAT");
    CHECK_STR_EQ(card_fmt_name(0u), "");
    CHECK_STR_EQ(card_fmt_name(1u), "FAT12");
    CHECK_STR_EQ(card_fmt_name(2u), "FAT16");
    CHECK_STR_EQ(card_fmt_name(4u), "exFAT");
    CHECK_STR_EQ(card_fmt_name(5u), "");
}

/* ------------------------------------------------------------- the format */

static card_fmt_code_t g_answer;    /* the format's */
static unsigned g_formats;
static bool g_make_fails;           /* the new volume takes no folder */

/* The card erased: another volume, empty. */
// cppcheck-suppress constParameterCallback
static card_fmt_code_t format(card_fmt_req_t *req, void *ctx)
{
    CHECK(ctx == &g_formats);
    CHECK_EQ(g_card.holds, 0);      /* a hold would refuse the format */
    ++g_formats;
    if (g_answer == CARD_FMT_OK) {
        const unsigned mount = g_card.mount;
        fresh();
        g_card.mount = mount + 1u;
        if (g_make_fails) {
            g_card.fail_call = FK_MKDIR;
            g_card.fail_nth = 1;
            g_card.fail_err = FM_ERR_IO;
        }
        req->fs_type = 4u;
    }
    return g_answer;
}

static card_fmt_req_t ask(const char *keep)
{
    card_fmt_req_t r;
    memset(&r, 0, sizeof(r));
    r.ask = CARD_FMT_FORMAT;
    r.mount = g_card.mount;
    (void)snprintf(r.keep, sizeof(r.keep), "%s", keep);
    g_formats = 0u;
    g_answer = CARD_FMT_OK;
    g_make_fails = false;
    return r;
}

static bool there(const char *dir)
{
    fm_stat_t st;
    return g_io.stat(g_io.ctx, dir, &st) == FM_OK && st.is_dir;
}

TEST_CASE(the_highest_servo_and_the_log_folders_are_made_again)
{
    fresh();
    fk_dir(&g_card, "Servos/KST_X10-0000A");
    fk_dir(&g_card, "Servos/HITEC-00009");
    fk_file(&g_card, "USER/LOGS/A.CSV", NULL, 9u);
    card_fmt_req_t r = ask("");
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_OK);
    CHECK_EQ(r.fs_type, 4u);
    CHECK_STR_EQ(r.keep, "KST_X10-0000A");
    CHECK(there("Servos/KST_X10-0000A"));
    CHECK(!there("Servos/HITEC-00009"));
    CHECK(there(CARD_AUTO_LOGS));
    CHECK(there(CARD_USER_LOGS));
    CHECK_EQ(g_card.holds, 0);
    /* The next id goes on behind it. */
    card_fmt_count_t c;
    CHECK_EQ(count(&c), FM_OK);
    CHECK_STR_EQ(c.top, "KST_X10-0000A");
    CHECK_EQ(c.files, 0u);
}

TEST_CASE(the_longest_id_and_folders_of_the_settings_are_made)
{
    fresh();
    fk_dir(&g_card, "Servos/ABCDEFGHIJKLMNOPQ-ZZZZZ");
    card_fmt_req_t r = ask("");
    (void)snprintf(r.user_logs, sizeof(r.user_logs), "MINE/RUNS");
    (void)snprintf(r.auto_logs, sizeof(r.auto_logs), "MINE");
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_OK);
    CHECK(there("Servos/ABCDEFGHIJKLMNOPQ-ZZZZZ"));
    CHECK(there("MINE/RUNS"));
    CHECK(!there("BENCH"));
}

TEST_CASE(a_card_without_servos_gets_no_servo_folder)
{
    fresh();
    card_fmt_req_t r = ask("");
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_OK);
    CHECK_STR_EQ(r.keep, "");
    CHECK(!there("Servos"));
}

TEST_CASE(the_higher_of_the_known_id_and_the_cards_is_kept)
{
    fresh();
    fk_dir(&g_card, "Servos/KST-00005");
    card_fmt_req_t r = ask("KST-00004");        /* made since the count */
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_STR_EQ(r.keep, "KST-00005");
    /* Known from before a format that failed: the card names none. */
    fresh();
    r = ask("KST-00005");
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_STR_EQ(r.keep, "KST-00005");
    CHECK(there("Servos/KST-00005"));
    /* `Servos` does not read. */
    fresh();
    fk_dir(&g_card, "Servos/KST-00005");
    g_card.fail_call = FK_WALK;
    g_card.fail_nth = 1;
    g_card.fail_err = FM_ERR_IO;
    r = ask("KST-00004");
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_OK);
    CHECK_STR_EQ(r.keep, "KST-00004");
}

TEST_CASE(a_card_that_does_not_mount_is_formatted_with_the_id_known)
{
    fresh();
    card_fmt_req_t r = ask("KST-00005");
    g_card.in = false;
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(g_formats, 1u);
    CHECK_EQ(r.code, CARD_FMT_OK);
    CHECK(there("Servos/KST-00005"));
}

TEST_CASE(another_card_since_the_press_is_not_formatted)
{
    fresh();
    card_fmt_req_t r = ask("");
    ++g_card.mount;
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_CHANGED);
    CHECK_EQ(g_formats, 0u);
}

TEST_CASE(a_format_that_ends_early_makes_no_folder)
{
    fresh();
    fk_dir(&g_card, "Servos/KST-00005");
    card_fmt_req_t r = ask("");
    g_answer = CARD_FMT_WRITE;
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_WRITE);
    CHECK_STR_EQ(r.keep, "KST-00005");      /* for the next try */
    CHECK_EQ(g_card.calls[FK_MKDIR], 0);
}

TEST_CASE(a_volume_that_takes_no_folder_is_said)
{
    fresh();
    fk_dir(&g_card, "Servos/KST-00005");
    card_fmt_req_t r = ask("");
    g_make_fails = true;
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(r.code, CARD_FMT_FOLDERS);
    CHECK_EQ(g_card.holds, 0);
    CHECK_STR_EQ(r.keep, "KST-00005");
    /* Pulled between the format and the folders. */
    fresh();
    r = ask("");
    g_card.fail_call = FK_HOLD;
    g_card.fail_nth = 2;
    g_card.fail_err = FM_ERR_CARD_GONE;
    g_answer = CARD_FMT_OK;
    card_fmt_run(&g_io, &r, format, &g_formats);
    CHECK_EQ(g_formats, 1u);
}

int main(void)
{
    fk_init(&g_card);
    RUN(each_kind_of_file_is_counted_where_it_lies);
    RUN(an_empty_card_counts_nothing);
    RUN(a_folder_that_does_not_read_leaves_the_rest_counted);
    RUN(a_card_pulled_or_swapped_ends_the_count);
    RUN(a_stop_ends_the_count_before_the_next_folder);
    RUN(more_folders_than_the_room_holds_are_said);
    RUN(each_reason_comes_in_its_order);
    RUN(the_format_a_size_becomes_and_its_name);
    RUN(the_highest_servo_and_the_log_folders_are_made_again);
    RUN(the_longest_id_and_folders_of_the_settings_are_made);
    RUN(a_card_without_servos_gets_no_servo_folder);
    RUN(the_higher_of_the_known_id_and_the_cards_is_kept);
    RUN(a_card_that_does_not_mount_is_formatted_with_the_id_known);
    RUN(another_card_since_the_press_is_not_formatted);
    RUN(a_format_that_ends_early_makes_no_folder);
    RUN(a_volume_that_takes_no_folder_is_said);
    fk_free(&g_card);
    return test_summary("card_fmt");
}
