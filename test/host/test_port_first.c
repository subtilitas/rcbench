/**
 * @file
 * @brief The port a screen starts at while nobody chose one: the first of its
 *        list, on the rbmod carrier J1-1 (port_order.h).
 *
 * RECEIVER's port and PLANE's PLUG, on V1, on V2, with the version not read
 * and on a module.  A port that was chosen or kept stays.  YGE's PORT and the
 * ESC programming's TARGET are in their own suites.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_page_rig.h"

#include "analyser_screen.h"
#include "port_picks.h"
#include "rx_link.h"
#include "settings.h"

/** @brief The surface the page asks to plug in. */
#define AIL PLANE_K_AILERON_L1

/* No port chosen: the first of the list, J1-1 on the carrier.  A port kept
 * by an older image stays, port 1 too, the list's last on the carrier. */
TEST_CASE(receivers_port_is_the_lists_first_until_one_is_chosen)
{
    const ui_screen_t *const scr = analyser_screen();
    bool open, restart;
    uint8_t port, bus;

    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        settings_init();
        scr->reset();
        pick_carrier(rev);
        scr->enter();
        scr->tick(0.016f);
        rx_want_poll(&open, &port, &bus, &restart);
        CHECK_EQ(pick_gpio(port + 1u), k_pick_j1[rev - 1u][0]);
        for (unsigned kept = 0u; kept < 4u; ++kept) {
            settings_set(SET_RX_PORT, (float)kept);
            scr->enter();
            rx_want_poll(&open, &port, &bus, &restart);
            CHECK_EQ(port, kept);
        }
    }
    /* The version not read, and a module: the link's order. */
    settings_init();
    for (unsigned k = 0u; k < 2u; ++k) {
        if (k == 0u) {
            rbmod_untold(BOARD_REV_NONE);
        } else {
            pick_done();
        }
        scr->tick(0.016f);
        rx_want_poll(&open, &port, &bus, &restart);
        CHECK_EQ(port, 0u);
    }
    settings_cancel_save();
    pick_done();
}

/* A servo without a port is asked into J1-1, the button the guide points at;
 * its own port stays.  The version not read, and a module: P1. */
TEST_CASE(a_servo_without_a_port_starts_at_the_first_plug)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        if (k < 2u) {
            pick_carrier((uint8_t)(OUTBIND_RBMOD_V1 + k));
        } else if (k == 2u) {
            rbmod_untold(BOARD_REV_NONE);
        } else {
            pick_done();
        }
        for (unsigned own = 0u; own <= 4u; ++own) {
            pg_place(false);
            pg_pose(PLANE_STEP_PLUG, PLANE_RUN_LIMIT_RUN, AIL);
            plane_ctl_edit()->pos[AIL].port = (uint8_t)own;
            pb.plug = 0u;
            pb_tick(0.016f);
            if (own != 0u) {
                CHECK_EQ(pb.plug, own);
            } else if (k < 2u) {
                CHECK_EQ(pick_gpio(pb.plug), k_pick_j1[k][0]);
            } else {
                CHECK_EQ(pb.plug, 1u);
            }
        }
    }
    pick_done();
}

int main(void)
{
    RUN(receivers_port_is_the_lists_first_until_one_is_chosen);
    RUN(a_servo_without_a_port_starts_at_the_first_plug);
    return test_summary("port_first");
}
