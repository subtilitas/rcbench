/**
 * @file
 * @brief The label's canvas in every geometry a printer file can name
 *        (label_geom_t): the T50M Pro's own bytes unchanged, each feed edge
 *        and dot 0 edge, LSB and MSB first, 0 or 1 black, the byte order
 *        turned around, the label at a fixed dot, the margins, and the roll
 *        limits at their ends.  A dot of every geometry is held against the
 *        engine's own line packing (prn_line_pack()).
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "label_bitmap.h"
#include "print_spec.h"
#include "prn_job.h"
#include "../../shared/ui/label/label_bitmap_test.h"

/** @brief Bitmaps of the cases. @{ */
static uint8_t s_a[LABEL_BMP_MAX];
static uint8_t s_b[LABEL_BMP_MAX];
static uint8_t s_line[LABEL_LINE_BYTES_MAX];
/** @} */
/** @brief A spec whose line packing prn_line_pack() reads. */
static prn_spec_t s_spec;

/** @brief Fail the case and return when @p c is false. */
#define REQUIRE(c)                                                         \
    do {                                                                   \
        if (!(c)) {                                                        \
            T_FAIL("required: %s", #c);                                    \
            return;                                                        \
        }                                                                  \
    } while (0)

/**
 * @brief A bitmap over a buffer.
 * @param b    the bitmap
 * @param bits the buffer, LABEL_BMP_MAX bytes
 * @param g    the geometry, NULL the T50M Pro's
 * @param w    roll width, mm
 * @param h    roll height, mm
 * @return label_bmp_init()'s answer
 */
static label_err_t bmp_on(label_bmp_t *b, uint8_t *bits,
                          const label_geom_t *g, uint8_t w, uint8_t h)
{
    const label_roll_t roll = { w, h };
    memset(b, 0, sizeof *b);
    b->bits = bits;
    b->cap = LABEL_BMP_MAX;
    return label_bmp_init_geom(b, g, &roll);
}

/**
 * @brief A pattern of dots that reaches every edge of the label.
 * @param b the bitmap
 */
static void draw(label_bmp_t *b)
{
    label_px(b, 0, 0);
    label_px(b, b->w - 1, 0);
    label_px(b, 0, b->cols - 1);
    label_px(b, b->w - 1, b->cols - 1);
    label_fill(b, 3, 5, 17, 9);
    for (int i = 0; i < (int)b->w && i < (int)b->cols; i += 7) {
        label_px(b, i, i);
    }
}

TEST_CASE(the_t50m_pro_geometry_named_is_the_default_byte_for_byte)
{
    label_bmp_t a;
    label_bmp_t b;
    REQUIRE(bmp_on(&a, s_a, NULL, 40u, 30u) == LABEL_OK);
    REQUIRE(bmp_on(&b, s_b, &label_geom_t50m, 40u, 30u) == LABEL_OK);
    draw(&a);
    draw(&b);
    CHECK_EQ(b.lines, 224);
    CHECK_EQ(b.cols, a.cols);
    CHECK_EQ(b.w, a.w);
    CHECK_EQ(b.off, a.off);
    CHECK(memcmp(s_a, s_b, (size_t)224u * 48u) == 0);
}

TEST_CASE(the_built_in_file_gives_the_t50m_pro_geometry)
{
    prn_perr_t err;
    REQUIRE(print_builtin_spec(PRINT_BUILTIN_T50M, &s_spec, &err));
    label_geom_t g;
    print_geom_of(&s_spec, &g);
    const label_geom_t *t = &label_geom_t50m;
    CHECK_EQ(g.head_dots, t->head_dots);
    CHECK_EQ(g.line_bytes, t->line_bytes);
    CHECK_EQ(g.msb, t->msb);
    CHECK_EQ(g.black0, t->black0);
    CHECK_EQ(g.reverse, t->reverse);
    CHECK_EQ(g.feed, t->feed);
    CHECK_EQ(g.dot0, t->dot0);
    CHECK_EQ(g.center, t->center);
    CHECK_EQ(g.mlead, t->mlead);
    CHECK_EQ(g.mtrail, t->mtrail);
    CHECK_EQ(g.w_min, t->w_min);
    CHECK_EQ(g.w_max, t->w_max);
    CHECK_EQ(g.h_min, t->h_min);
    CHECK_EQ(g.h_max, t->h_max);
}

/**
 * @brief The engine's form of geometry @p g: the same head, edges and place,
 *        packed LSB first with 1 black in byte order.
 * @param g the geometry
 * @return the plain one
 */
static label_geom_t plain_of(const label_geom_t *g)
{
    label_geom_t p = *g;
    p.msb = false;
    p.black0 = false;
    p.reverse = false;
    return p;
}

TEST_CASE(every_packing_and_edge_matches_the_engines_line_packing)
{
    static const uint8_t feeds[4] = { LABEL_EDGE_TOP, LABEL_EDGE_BOTTOM,
                                      LABEL_EDGE_LEFT, LABEL_EDGE_RIGHT };
    unsigned cases = 0u;
    for (unsigned f = 0u; f < 4u; ++f) {
        for (unsigned d = 0u; d < 2u; ++d) {
            const bool vertical = feeds[f] <= LABEL_EDGE_BOTTOM;
            const uint8_t dot0 = vertical
                ? (d == 0u ? LABEL_EDGE_LEFT : LABEL_EDGE_RIGHT)
                : (d == 0u ? LABEL_EDGE_TOP : LABEL_EDGE_BOTTOM);
            for (unsigned k = 0u; k < 8u; ++k) {
                label_geom_t g = label_geom_t50m;
                /* a head of 300 dots in 40 bytes: 20 bytes and 4 bits of
                 * padding past the dots */
                g.head_dots = 300u;
                g.line_bytes = 40u;
                g.w_max = 30u;
                g.h_max = 40u;
                g.feed = feeds[f];
                g.dot0 = dot0;
                g.msb = (k & 1u) != 0u;
                g.black0 = (k & 2u) != 0u;
                g.reverse = (k & 4u) != 0u;
                const label_geom_t p = plain_of(&g);
                label_bmp_t a;
                label_bmp_t b;
                REQUIRE(bmp_on(&a, s_a, &p, 25u, 35u) == LABEL_OK);
                REQUIRE(bmp_on(&b, s_b, &g, 25u, 35u) == LABEL_OK);
                draw(&a);
                draw(&b);
                memset(&s_spec, 0, sizeof s_spec);
                s_spec.head_dots = g.head_dots;
                s_spec.line_bytes = g.line_bytes;
                s_spec.line_msb = g.msb;
                s_spec.line_black0 = g.black0;
                s_spec.line_reverse = g.reverse;
                bool same = true;
                for (unsigned i = 0u; i < b.lines; ++i) {
                    prn_line_pack(&s_spec, s_a + (size_t)i * 40u, s_line);
                    same = same && memcmp(s_line, s_b + (size_t)i * 40u,
                                          40u) == 0;
                }
                CHECK(same);
                /* the reading coordinates read back in both */
                CHECK(label_px_at(&b, 0, 0));
                CHECK(label_px_at(&b, b.w - 1, b.cols - 1));
                CHECK(!label_px_at(&b, 1, 0));
                ++cases;
            }
        }
    }
    CHECK_EQ(cases, 64u);
}

TEST_CASE(the_feed_edge_and_the_dot0_edge_place_a_dot)
{
    label_geom_t g = label_geom_t50m;
    label_bmp_t b;
    /* top first, dot 0 at the left edge: x is the dot, y the line */
    g.dot0 = LABEL_EDGE_LEFT;
    REQUIRE(bmp_on(&b, s_a, &g, 40u, 30u) == LABEL_OK);
    label_px(&b, 5, 9);
    CHECK_EQ(s_a[9u * 48u + (32u + 5u) / 8u], 1u << ((32u + 5u) % 8u));
    /* left edge first: the label's width runs along the feed */
    g.feed = LABEL_EDGE_LEFT;
    g.dot0 = LABEL_EDGE_TOP;
    REQUIRE(bmp_on(&b, s_a, &g, 40u, 30u) == LABEL_OK);
    CHECK_EQ(b.w, 224);
    CHECK_EQ(b.cols, 320);
    CHECK_EQ(b.lines, 224);
    label_px(&b, 5, 9);
    CHECK_EQ(s_a[5u * 48u + (32u + 9u) / 8u], 1u << ((32u + 9u) % 8u));
    /* bottom first, dot 0 at the bottom: both counted from the far edges */
    g.feed = LABEL_EDGE_RIGHT;
    g.dot0 = LABEL_EDGE_BOTTOM;
    REQUIRE(bmp_on(&b, s_a, &g, 40u, 30u) == LABEL_OK);
    label_px(&b, 0, 0);
    const unsigned line = 223u;
    const unsigned dot = 32u + 319u;
    CHECK_EQ(s_a[line * 48u + dot / 8u], 1u << (dot % 8u));
}

TEST_CASE(a_0_black_canvas_starts_all_ones_and_a_dot_clears_its_bit)
{
    label_geom_t g = label_geom_t50m;
    g.black0 = true;
    label_bmp_t b;
    REQUIRE(bmp_on(&b, s_a, &g, 40u, 30u) == LABEL_OK);
    for (size_t i = 0u; i < (size_t)224u * 48u; ++i) {
        if (s_a[i] != 0xFFu) {
            T_FAIL("byte %u not white", (unsigned)i);
            return;
        }
    }
    CHECK(!label_px_at(&b, 0, 0));
    label_px(&b, 0, 0);
    CHECK(label_px_at(&b, 0, 0));
    /* x 0 is head dot 32 + 319 = 351: byte 43, bit 7 */
    CHECK_EQ(s_a[43], 0x7Fu);
}

TEST_CASE(a_label_at_a_fixed_dot_sits_there_and_past_the_head_is_too_large)
{
    label_geom_t g = label_geom_t50m;
    g.center = false;
    g.align = 64u;
    label_bmp_t b;
    REQUIRE(bmp_on(&b, s_a, &g, 40u, 30u) == LABEL_OK);
    CHECK_EQ(b.off, 64);
    label_px(&b, 319, 0);
    CHECK_EQ(s_a[64u / 8u], 1u);
    /* 64 + 40 x 8 = 384: the last dot; one dot more is past the head */
    g.align = 65u;
    CHECK_EQ(bmp_on(&b, s_a, &g, 40u, 30u), LABEL_TOO_LARGE);
    g.align = 64u;
    CHECK_EQ(bmp_on(&b, s_a, &g, 41u, 30u), LABEL_TOO_LARGE);
}

TEST_CASE(the_margins_and_the_roll_limits_hold_at_their_ends)
{
    label_geom_t g = label_geom_t50m;
    uint16_t w = 0u;
    uint16_t cols = 0u;
    uint16_t lines = 0u;
    const label_roll_t r4030 = { 40u, 30u };
    g.mlead = 0u;
    g.mtrail = 24u;
    CHECK_EQ(label_roll_check_geom(&g, &r4030, &w, &cols, &lines), LABEL_OK);
    CHECK_EQ(lines, 216);
    CHECK_EQ(cols, 216);
    CHECK_EQ(w, 320);
    CHECK_EQ(label_bmp_bytes_geom(&g, &r4030), (size_t)216u * 48u);
    /* the file's limits, 20 to 40mm by 25 to 60mm */
    g = label_geom_t50m;
    g.w_min = 20u;
    g.w_max = 40u;
    g.h_min = 25u;
    g.h_max = 60u;
    const label_roll_t at[] = {
        { 20u, 25u }, { 40u, 60u }, { 19u, 30u }, { 41u, 30u },
        { 30u, 24u }, { 30u, 61u }, { 0u, 30u },
    };
    const label_err_t want[] = {
        LABEL_OK, LABEL_OK, LABEL_TOO_SMALL, LABEL_TOO_LARGE,
        LABEL_TOO_SMALL, LABEL_TOO_LARGE, LABEL_NO_LABEL,
    };
    for (unsigned i = 0u; i < sizeof at / sizeof at[0]; ++i) {
        CHECK_EQ(label_roll_check_geom(&g, &at[i], NULL, NULL, NULL),
                 want[i]);
    }
    /* the layout's own floor of 75 dots by 20mm stays under looser
     * limits: 9mm is 72 dots, 10mm 80 */
    g.w_min = 9u;
    g.h_min = 10u;
    const label_roll_t r9 = { 9u, 30u };
    const label_roll_t r10 = { 10u, 30u };
    const label_roll_t r19 = { 30u, 19u };
    const label_roll_t r15 = { 15u, 20u };
    CHECK_EQ(label_roll_check_geom(&g, &r9, NULL, NULL, NULL),
             LABEL_TOO_SMALL);
    CHECK_EQ(label_roll_check_geom(&g, &r10, NULL, NULL, NULL), LABEL_OK);
    CHECK_EQ(label_roll_check_geom(&g, &r19, NULL, NULL, NULL),
             LABEL_TOO_SMALL);
    CHECK_EQ(label_roll_check_geom(&g, &r15, NULL, NULL, NULL), LABEL_OK);
    /* margins that take the whole label leave nothing to print */
    g.mlead = 80u;
    g.mtrail = 80u;
    CHECK_EQ(label_roll_check_geom(&g, &r15, NULL, NULL, NULL),
             LABEL_TOO_SMALL);
    CHECK_EQ(label_bmp_bytes_geom(&g, &r15), 0u);
}

int main(void)
{
    RUN(the_t50m_pro_geometry_named_is_the_default_byte_for_byte);
    RUN(the_built_in_file_gives_the_t50m_pro_geometry);
    RUN(every_packing_and_edge_matches_the_engines_line_packing);
    RUN(the_feed_edge_and_the_dot0_edge_place_a_dot);
    RUN(a_0_black_canvas_starts_all_ones_and_a_dot_clears_its_bit);
    RUN(a_label_at_a_fixed_dot_sits_there_and_past_the_head_is_too_large);
    RUN(the_margins_and_the_roll_limits_hold_at_their_ends);
    return test_summary("label_geom");
}
