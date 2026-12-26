/**
 * @file
 * @brief The names of the files LOGS shows side by side: what tells them
 *        apart in the cells there are.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "log_label.h"

#define LOG_LABEL_FILES 4

static log_info_t g_info[LOG_LABEL_FILES];
static log_label_file_t g_f[LOG_LABEL_FILES];
static bool g_cell;

/** @brief File @p i with its name and `info` cell. */
static void file(int i, const char *name, const char *dut, const char *note,
                 const char *id)
{
    memset(&g_info[i], 0, sizeof(g_info[i]));
    (void)snprintf(g_info[i].dut, sizeof(g_info[i].dut), "%s", dut);
    (void)snprintf(g_info[i].note, sizeof(g_info[i].note), "%s", note);
    (void)snprintf(g_info[i].id, sizeof(g_info[i].id), "%s", id);
    g_f[i] = (log_label_file_t){ name, &g_info[i] };
}

/** @brief The name of file @p at of the first @p n. */
static const char *label(int n, int at, int cells)
{
    static char out[64];
    g_cell = log_label(g_f, n, at, cells, out, sizeof(out));
    CHECK((int)gfx_text_cells(out) <= cells);
    return out;
}

/* The runs of one labelled servo: DUT NAME and the id are alike. */
TEST_CASE(runs_of_one_servo_show_their_run)
{
    file(0, "limit run_012.csv", "SERVO", "", "KST_X10-0000A");
    file(1, "Servos/KST_X10-0000A/limit run_007.csv", "SERVO", "",
         "KST_X10-0000A");
    file(2, "", "", "", "");
    CHECK_STR_EQ(label(3, 0, 14), "limit run_012");
    CHECK(!g_cell);
    CHECK_STR_EQ(label(3, 1, 14), "limit run_007");
    /* A DUT NAME of its own does not tell them apart either. */
    file(0, "limit run_012.csv", "ELEVATOR", "", "KST_X10-0000A");
    file(1, "limit run_007.csv", "ELEVATOR", "", "KST_X10-0000A");
    CHECK_STR_EQ(label(2, 0, 14), "limit run_012");
    /* A note does. */
    file(1, "limit run_007.csv", "ELEVATOR", "dry", "KST_X10-0000A");
    CHECK_STR_EQ(label(2, 0, 14), "ELEVATOR");
    CHECK_STR_EQ(label(2, 1, 14), "ELEVATOR dry");
    CHECK(g_cell);
}

TEST_CASE(servos_that_were_never_named_show_their_id)
{
    file(0, "LIMIT012.CSV", "SERVO", "", "KST_X10-0000A");
    file(1, "LIMIT007.CSV", "SERVO", "", "KST_X10-0000B");
    CHECK_STR_EQ(label(2, 0, 14), "KST_X10-0000A");
    CHECK_STR_EQ(label(2, 1, 14), "KST_X10-0000B");
    CHECK(g_cell);
    /* One of them without a label keeps its file's name. */
    file(1, "LIMIT007.CSV", "SERVO", "", "");
    CHECK_STR_EQ(label(2, 1, 14), "LIMIT007");
    CHECK_STR_EQ(label(2, 0, 14), "KST_X10-0000A");
}

/* Alike in the cells there are is alike. */
TEST_CASE(names_that_differ_past_their_cut_tell_nothing)
{
    file(0, "LIMIT012.CSV", "MG90S #2", "greased it today", "");
    file(1, "LIMIT007.CSV", "MG90S #2", "greased it twice", "");
    CHECK_STR_EQ(label(2, 0, 14), "greased it tod");
    CHECK_STR_EQ(label(2, 0, 12), "LIMIT012");
    CHECK_STR_EQ(label(2, 0, 25), "MG90S #2 greased it today");
    /* A third file keeps what tells it from both. */
    file(2, "LIMIT006.CSV", "MG90S #2", "dry", "");
    CHECK_STR_EQ(label(3, 2, 12), "MG90S #2 dry");
    CHECK_STR_EQ(label(3, 1, 12), "LIMIT007");
}

TEST_CASE(one_file_shows_its_name_or_its_own)
{
    file(0, "SERVO013.CSV", "MG90S", "", "");
    CHECK_STR_EQ(label(1, 0, 14), "MG90S");
    file(0, "SERVO013.CSV", "SERVO", "", "");
    CHECK_STR_EQ(label(1, 0, 14), "SERVO013");
    g_f[0].info = NULL;
    CHECK_STR_EQ(label(1, 0, 14), "SERVO013");
    g_f[0].name = NULL;
    CHECK_STR_EQ(label(1, 0, 14), "");
    /* A letter of 2 bytes is not cut in half. */
    file(0, "A.CSV", "Höhenruder", "ÄÖÜ", "");
    CHECK_STR_EQ(label(1, 0, 12), "Höhenruder Ä");
    file(0, "A.CSV", "", "dry", "");
    CHECK_STR_EQ(label(1, 0, 12), "dry");
}

int main(void)
{
    RUN(runs_of_one_servo_show_their_run);
    RUN(servos_that_were_never_named_show_their_id);
    RUN(names_that_differ_past_their_cut_tell_nothing);
    RUN(one_file_shows_its_name_or_its_own);
    return test_summary("log_label");
}
