/**
 * @file
 * @brief The narrow servo label: a label under 15mm wide, on the ORGSTA
 *        S001's geometry (96 dots, 12B lines, MSB first, top edge first,
 *        dot 0 at the left, 8 lead lines).  The code at 3 dots a module,
 *        centered; DUT NAME alone under it where set, else the id's lines;
 *        the test label's lines; the refusals under 75 dots and under the
 *        code's height; the T50M Pro's 15mm limit kept.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "label_layout.h"
#include "../../shared/ui/label/label_bitmap_test.h"
#include "../../shared/ui/label/label_layout_test.h"

static uint8_t s_bits[LABEL_BMP_MAX];
static label_bmp_t s_bmp;
static label_info_t s_info;

/** @brief The S001's geometry, as orgsta-s001.prn gives it, with a roll
 *         limit of 9 to 12mm across so the floor of 75 dots is reached. */
static const label_geom_t k_s001 = {
    .head_dots = 96u, .line_bytes = 12u, .msb = true, .black0 = false,
    .reverse = false, .feed = LABEL_EDGE_TOP, .dot0 = LABEL_EDGE_LEFT,
    .center = true, .align = 0u, .mlead = 8u, .mtrail = 0u,
    .w_min = 9u, .w_max = 12u, .h_min = 10u, .h_max = 200u,
};

/**
 * @brief Lay out a servo label on the S001 geometry.
 * @param w    width, mm
 * @param h    height, mm
 * @param id   the id
 * @param dut  DUT NAME
 * @return label_layout_geom()'s answer
 */
static label_err_t lay(uint8_t w, uint8_t h, const char *id, const char *dut)
{
    const label_roll_t roll = { w, h };
    const label_text_t t = { id, dut };
    s_bmp = (label_bmp_t){ .bits = s_bits, .cap = sizeof s_bits };
    return label_layout_geom(&k_s001, &roll, &t, &s_bmp, &s_info);
}

/**
 * @brief Every dot of the code's block is its module.
 * @return the count of dots that differ
 */
static long block_errors(void)
{
    const int m = s_info.module;
    const int q = (int)LABEL_QUIET * m;
    long bad = 0;
    for (int y = 0; y < s_info.qr_side; y++) {
        for (int x = 0; x < s_info.qr_side; x++) {
            const bool want = x >= q && y >= q
                && label_qr_module(&s_info, (x - q) / m, (y - q) / m);
            bad += label_px_at(&s_bmp, s_info.qr_x + x, s_info.qr_y + y)
                   != want;
        }
    }
    return bad;
}

/**
 * @brief Each drawn line under the code, inside the label and 8 dots from
 *        each side.
 * @return the count of lines that are not
 */
static int lines_astray(void)
{
    int bad = 0;
    for (unsigned i = 0u; i < LABEL_LINES; i++) {
        const label_line_t *l = &s_info.line[i];
        if (l->face == NULL) {
            continue;
        }
        if (l->x < 8 || l->x + l->w > s_bmp.w - 8
            || l->y < s_info.qr_y + s_info.qr_side
            || l->y + l->h > s_bmp.cols) {
            printf("      line %u astray: %d,%d %ux%u\n", i, l->x, l->y,
                   (unsigned)l->w, (unsigned)l->h);
            bad++;
        }
    }
    return bad;
}

/**
 * @brief Black dots in the bits past a line's 96 dots: none, as 12B hold
 *        exactly 96.  Black dots of the head lines in the image: some.
 * @return the count of black dots
 */
static long black_dots(void)
{
    long n = 0;
    for (size_t i = 0u; i < (size_t)s_bmp.lines * 12u; i++) {
        for (unsigned b = 0u; b < 8u; b++) {
            n += (s_bits[i] >> b) & 1u;
        }
    }
    return n;
}

TEST_CASE(a_12mm_label_holds_version_1_at_3_dots_centered)
{
    CHECK_EQ(lay(12u, 30u, "KST_X10-0000A", ""), LABEL_OK);
    CHECK_EQ(s_bmp.w, 96);
    CHECK_EQ(s_bmp.cols, 232); /* 240 less the 8 lead lines */
    CHECK_EQ(s_info.version, 1);
    CHECK_EQ(s_info.module, 3);
    CHECK_EQ(s_info.qr_side, 75);
    CHECK_EQ(s_info.qr_x, 10);
    CHECK_EQ(s_info.qr_y, 4);
    CHECK(s_info.stacked);
    CHECK_EQ(block_errors(), 0);
    CHECK_EQ(lines_astray(), 0);
    /* no DUT NAME: the id's two lines in the largest faces of 80 dots */
    CHECK(s_info.line[0].face == &gfx_font_10x20);
    CHECK_STR_EQ(s_info.line[0].text, "KST_X10-");
    CHECK(s_info.line[1].face == &gfx_font_16x28);
    CHECK_STR_EQ(s_info.line[1].text, "0000A");
    CHECK_EQ(s_info.line[0].y, 83);
    CHECK(s_info.line[2].face == NULL);
    CHECK(black_dots() > 0);
}

TEST_CASE(dut_name_stands_alone_under_the_code_where_set)
{
    CHECK_EQ(lay(12u, 30u, "KST_X10-0000A", "WING LEFT"), LABEL_OK);
    CHECK_EQ(s_info.module, 3);
    CHECK(s_info.line[0].face == NULL);
    CHECK(s_info.line[1].face == NULL);
    /* 80 dots: 16x28 holds 5 cells a line, WING / LEFT */
    CHECK(s_info.line[2].face == &gfx_font_16x28);
    CHECK_STR_EQ(s_info.line[2].text, "WING");
    CHECK_STR_EQ(s_info.line[3].text, "LEFT");
    CHECK_EQ(s_info.line[2].y, 83);
    CHECK_EQ(block_errors(), 0);
    CHECK_EQ(lines_astray(), 0);
    /* a DUT NAME of only spaces is no DUT NAME: the id */
    CHECK_EQ(lay(12u, 30u, "KST_X10-0000A", "   "), LABEL_OK);
    CHECK_STR_EQ(s_info.line[1].text, "0000A");
}

TEST_CASE(a_23_character_id_is_version_2_at_87_dots)
{
    CHECK_EQ(lay(12u, 30u, "KST X10 HV WING L-ZZZZZ", ""), LABEL_OK);
    CHECK_EQ(s_info.version, 2);
    CHECK_EQ(s_info.module, 3);
    CHECK_EQ(s_info.qr_side, 87);
    CHECK_EQ(s_info.qr_x, 4);
    CHECK_EQ(block_errors(), 0);
    CHECK_EQ(lines_astray(), 0);
    CHECK(s_info.line[1].face != NULL);
    CHECK_EQ(lay(12u, 30u, "KST X10 HV WING L-ZZZZZ", "AILERON RIGHT"),
             LABEL_OK);
    CHECK_EQ(s_info.qr_side, 87);
    CHECK(s_info.line[2].face != NULL);
    CHECK_EQ(lines_astray(), 0);
}

TEST_CASE(the_test_label_keeps_its_lines_on_12mm)
{
    const label_roll_t roll = { 12u, 30u };
    s_bmp = (label_bmp_t){ .bits = s_bits, .cap = sizeof s_bits };
    CHECK_EQ(label_layout_test_geom(&k_s001, &roll, "0.23.17", &s_bmp,
                                    &s_info),
             LABEL_OK);
    CHECK_EQ(s_info.module, 3);
    CHECK_STR_EQ(s_info.line[0].text, "RCBENCH");
    CHECK_STR_EQ(s_info.line[1].text, "0.23.17");
    CHECK_EQ(block_errors(), 0);
    CHECK_EQ(lines_astray(), 0);
}

TEST_CASE(under_75_dots_or_under_the_codes_height_is_too_small)
{
    /* 9mm is 72 dots: under the floor */
    CHECK_EQ(lay(9u, 30u, "KST_X10-0000A", ""), LABEL_TOO_SMALL);
    /* 10mm, 80 dots: version 1 fits, version 2 (87 dots) does not */
    CHECK_EQ(lay(10u, 30u, "KST_X10-0000A", ""), LABEL_OK);
    CHECK_EQ(s_info.qr_side, 75);
    CHECK_EQ(lay(10u, 30u, "KST X10 HV WING L-ZZZZZ", ""), LABEL_TOO_SMALL);
    /* the code needs H - 28 >= 75: 20mm is 152 lines, taken; the floor
     * of 20mm stands under that */
    CHECK_EQ(lay(12u, 20u, "KST_X10-0000A", ""), LABEL_OK);
    CHECK_EQ(lay(12u, 19u, "KST_X10-0000A", ""), LABEL_TOO_SMALL);
    /* the T50M Pro's own limit of 15mm stays */
    const label_roll_t r = { 12u, 30u };
    CHECK_EQ(label_roll_check(&r, NULL, NULL), LABEL_TOO_SMALL);
}

int main(void)
{
    RUN(a_12mm_label_holds_version_1_at_3_dots_centered);
    RUN(dut_name_stands_alone_under_the_code_where_set);
    RUN(a_23_character_id_is_version_2_at_87_dots);
    RUN(the_test_label_keeps_its_lines_on_12mm);
    RUN(under_75_dots_or_under_the_codes_height_is_too_small);
    return test_summary("label_narrow");
}
