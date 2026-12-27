/**
 * @file
 * @brief What each screen says of itself in its table (ui_screen_t), read
 *         through the router: its picture drawn anew when the router asks,
 *         where its home tag leads, and whether it opens under the logic
 *         analyser image.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "link_pages_identity.h"

/** @brief A colour neither theme has. */
#define SCRIBBLE GFX_RGB(255, 0, 255)

static gfx_color_t   two[2][W * H];
static gfx_canvas_t  bufs[2];

/* The pixels of a buffer that still hold the scribble. */
static int scribbled(int b)
{
    int n = 0;
    for (int i = 0; i < W * H; ++i) {
        n += two[b][i] == SCRIBBLE;
    }
    return n;
}

/* Two frames, one into each buffer. */
static void both(void)
{
    for (int b = 0; b < 2; ++b) {
        ui_router_render(&bufs[b], b);
    }
}

static void bufs_init(void)
{
    for (int b = 0; b < 2; ++b) {
        gfx_canvas_init(&bufs[b], two[b], W, H, W);
    }
}

/* The IOmcu answers with its normal image or the logic analyser's. */
static void link(bool la)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.capabilities = la ? (uint16_t)LINK_CAP_LA_IMAGE : 0u;
    ui_router_set_status(&st);
}

/* A change of theme or language, an alert that goes: the router asks every
 * screen, and nothing of what was in the buffers stays. */
TEST_CASE(every_screen_draws_itself_whole_when_the_router_asks)
{
    bufs_init();
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        fresh();
        link(false);
        ui_router_goto((ui_screen_id_t)id);
        CHECK_EQ(ui_router_current(), (ui_screen_id_t)id);
        both();
        both();
        for (int b = 0; b < 2; ++b) {
            CHECK_EQ(scribbled(b), 0);
            gfx_clear(&bufs[b], SCRIBBLE);
        }
        ui_router_invalidate();
        both();
        for (int b = 0; b < 2; ++b) {
            if (scribbled(b) != 0) {
                T_FAIL("screen %d, buffer %d: %d pixels kept", id, b,
                       scribbled(b));
            }
        }
    }
}

/* The screens that read or drive the IOmcu's outputs, sensors or supply stay
 * shut while it runs the logic analyser image; every other opens. */
TEST_CASE(the_la_image_shuts_the_screens_of_the_outputs)
{
    static const ui_screen_id_t k_shut[] = {
        SCREEN_MOTOR, SCREEN_SERVO, SCREEN_ANALYSER, SCREEN_BALANCE,
        SCREEN_OUTPUTS, SCREEN_SUPPLY, SCREEN_SERVO_LIVE, SCREEN_SERVO_SWEEP,
        SCREEN_SERVO_TEST, SCREEN_SERVO_LIMRUN, SCREEN_SERVO_RUDDER,
        SCREEN_SERVO_RAUTO, SCREEN_SERVO_KST, SCREEN_SERVO_HITEC,
    };
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        bool shut = false;
        for (size_t i = 0u; i < sizeof(k_shut) / sizeof(k_shut[0]); ++i) {
            shut = shut || k_shut[i] == (ui_screen_id_t)id;
        }
        fresh();
        to_overview();
        link(true);
        ui_router_goto((ui_screen_id_t)id);
        if ((ui_router_current() == (ui_screen_id_t)id) == shut) {
            T_FAIL("screen %d: shut is %d", id, (int)!shut);
        }
    }
}

/* A screen a tile of SETUP opens names SETUP as its parent, and no other
 * does but LAYOUT, whose tile a board with soldered pins adds. */
TEST_CASE(the_screens_of_setups_tiles_name_it_as_their_parent)
{
    fresh();
    for (int id = 0; id < SCREEN_COUNT; ++id) {
        bool tile = id == SCREEN_LAYOUT;
        for (int i = 0; i < settings_hub_tiles(); ++i) {
            tile = tile || (id != SCREEN_SETUP
                            && settings_hub_tile_screen(i)
                                   == (ui_screen_id_t)id);
        }
        if ((ui_router_parent((ui_screen_id_t)id) == SCREEN_SETUP) != tile) {
            T_FAIL("screen %d: a tile opens it: %d", id, (int)tile);
        }
    }
}

int main(void)
{
    RUN(every_screen_draws_itself_whole_when_the_router_asks);
    RUN(the_la_image_shuts_the_screens_of_the_outputs);
    RUN(the_screens_of_setups_tiles_name_it_as_their_parent);
    return test_summary("screen_table");
}
