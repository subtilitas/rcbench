/**
 * @file
 * @brief One finger over failed reads (shared/touch/touch_hold.c), alone and
 *         through the touch nodes' gesture (shared/dial, nui_touch_step()).
 *
 * The failures this is about: a failed I2C read between two good ones that
 * counts as a lift, so one press gives two taps, the second on the page the
 * first one opened; a controller gone silent that keeps a key pressed; a
 * finger lost that way whose end counts as a tap.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "nui.h"
#include "touch_hold.h"

/** @brief The button's action. */
#define ACT 7u

/**
 * @brief The taps a run of reads gives on a button, stepped as
 *        node_rdisp.c's input_step() does.
 * @param reads one character a read: `f` a finger on the button, `.` none,
 *              `x` a failed read
 * @param pressed receives whether the button is drawn pressed at the end
 * @return the taps
 */
static unsigned taps(const char *reads, bool *pressed)
{
    static nui_page_t p;
    nui_page_init(&p, NUI_GEO_RECT);
    const nui_btn_t b = { "OK", ACT, 0u, 0u };
    nui_buttons(&p, 100, &b, 1u);
    const nui_item_t *it = nui_find(&p, ACT);
    CHECK(it != NULL);
    if (it == NULL) {
        return 0u;
    }
    touch_hold_t h;
    nui_touch_t t;
    touch_hold_init(&h);
    nui_touch_init(&t);
    unsigned n = 0u;
    uint32_t now = 1000u;
    for (const char *r = reads; *r != '\0'; ++r, now += 20u) {
        const touch_rd_t rd = *r == 'f' ? TOUCH_RD_FINGER
                              : *r == '.' ? TOUCH_RD_NONE : TOUCH_RD_FAILED;
        int x = rd == TOUCH_RD_FINGER ? it->r.x + it->r.w / 2 : 0;
        int y = rd == TOUCH_RD_FINGER ? it->r.y + it->r.h / 2 : 0;
        const touch_hold_ev_t e = touch_hold_step(&h, rd, &x, &y);
        if (e == TOUCH_HOLD_LOST) {
            nui_touch_init(&t);
        }
        nui_ev_t ev;
        nui_touch_step(&t, &p, e == TOUCH_HOLD_DOWN, x, y, now, &ev);
        n += ev.tap == ACT ? 1u : 0u;
    }
    *pressed = nui_touch_pressed(&t, &p) == ACT;
    return n;
}

TEST_CASE(a_failed_read_in_a_press_gives_one_tap)
{
    static const struct {
        const char *reads;   /**< the reads */
        unsigned    taps;    /**< the taps they give */
        bool        pressed; /**< the button's look after them */
    } k[] = {
        { "ff.", 1u, false },         { "ffxff.", 1u, false },
        { "ffxxxff.", 1u, false },    { "fxfxfxfxfxf.", 1u, false },
        { "ffxxx", 0u, true },        { "ffxxx.", 1u, false },
        { "ffxxxx", 0u, false },      { "ffxxxx.", 0u, false },
        { "ffxxxxxxxx..", 0u, false }, { "xxxxxx", 0u, false },
        { ".x.x.", 0u, false },       { "xff.x", 1u, false },
        { "ffxxxxff.", 1u, false },   { "ff.xff.", 2u, false },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        bool pressed = false;
        const unsigned n = taps(k[i].reads, &pressed);
        if (n != k[i].taps || pressed != k[i].pressed) {
            T_FAIL("%s: %u taps, pressed %d", k[i].reads, n, pressed);
        }
    }
}

TEST_CASE(a_failed_read_keeps_the_last_place_for_three_reads)
{
    touch_hold_t h;
    touch_hold_init(&h);
    int x = 40;
    int y = 200;
    CHECK_EQ(touch_hold_step(&h, TOUCH_RD_FINGER, &x, &y), TOUCH_HOLD_DOWN);
    for (unsigned i = 0u; i < TOUCH_HOLD_FAILS; ++i) {
        x = y = -1;
        CHECK_EQ(touch_hold_step(&h, TOUCH_RD_FAILED, &x, &y),
                 TOUCH_HOLD_DOWN);
        CHECK_EQ(x, 40);
        CHECK_EQ(y, 200);
    }
    CHECK_EQ(TOUCH_HOLD_FAILS, 3u);
    CHECK_EQ(touch_hold_step(&h, TOUCH_RD_FAILED, &x, &y), TOUCH_HOLD_LOST);
    /* Lost once; then no finger, however long the reads fail. */
    CHECK_EQ(touch_hold_step(&h, TOUCH_RD_FAILED, &x, &y), TOUCH_HOLD_UP);
    CHECK_EQ(touch_hold_step(&h, TOUCH_RD_NONE, &x, &y), TOUCH_HOLD_UP);
}

int main(void)
{
    RUN(a_failed_read_in_a_press_gives_one_tap);
    RUN(a_failed_read_keeps_the_last_place_for_three_reads);
    return test_summary("touch_hold");
}
