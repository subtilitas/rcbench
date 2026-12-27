/**
 * @file
 * @brief The power node's values without a screen
 *         (firmware/node/main/screen/node_vmodel.c), as the round faces read
 *         them: the model compiled with no drawing code.
 *
 * The failures this is about: a model that needs the 320 x 240 screen's
 * drawing to link, a unit that differs from the one the screen draws,
 * and a unit read past its table.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "node_vmodel.h"

TEST_CASE(each_quantity_has_its_unit_and_another_none)
{
    CHECK_STR_EQ(nv_unit(NV_Q_V), "V");
    CHECK_STR_EQ(nv_unit(NV_Q_A), "A");
    CHECK_STR_EQ(nv_unit(NV_Q_W), "W");
    CHECK_STR_EQ(nv_unit(NV_Q_N), "");
    CHECK_STR_EQ(nv_unit(-1), "");
}

TEST_CASE(a_frame_and_its_texts_come_without_a_screen)
{
    nv_stats_t s;
    nv_frame_t f;
    char t[12];
    nv_stats_init(&s);
    nv_stats_add(&s, 25200, 35250000);
    nv_stats_add(&s, 25000, 34750000);
    nv_stats_frame(&s, &f);
    CHECK(f.ok);
    CHECK_EQ(f.val[NV_Q_V], 25100);
    CHECK_EQ(f.val[NV_Q_A], 35000);
    CHECK_EQ(f.ext[NV_Q_A].hi, 35250);
    CHECK_EQ(f.ext[NV_Q_A].lo, 34750);
    CHECK_EQ(nv_fmt_unit(NV_Q_V, f.val[NV_Q_V], t, sizeof t), 6u);
    CHECK_STR_EQ(t, "25.10V");
    CHECK_EQ(nv_fmt_unit(NV_Q_W, f.val[NV_Q_W], t, sizeof t), 4u);
    CHECK_STR_EQ(t, "879W");
}

int main(void)
{
    RUN(each_quantity_has_its_unit_and_another_none);
    RUN(a_frame_and_its_texts_come_without_a_screen);
    return test_summary("node_vmodel");
}
