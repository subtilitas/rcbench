/**
 * @file render_plane_fine.c
 * @brief FINE CENTER's pages for tools/render_ui.py (render_plane_int.h).
 *
 * The view struct is posed; plane_batch_fine.c fills it from a run.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "servo_str.h"
#include "srvn_screen.h"
#include "ui_text.h"

/* Last: PLANE's own state. */
#include "../../shared/ui/plane/plane_batch_int.h"

/** @brief The band and the bench under a page.
 *  @param power the supply output is on  @param armed the servo has a pulse */
static void bench(bool power, bool armed)
{
    ui_bench_status_t st = *ui_router_status();
    st.armed = armed;
    st.armed_roles = armed ? UI_ARMED_SERVO : 0u;
    st.supply[BAND_SUPPLY_MAIN] = (band_supply_t){
        .state = (uint8_t)(power ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF),
        .mv = 5000u, .has_mv = power };
    ui_router_set_status(&st);
}

void rplane_pose_fine(const char *what)
{
    static const struct {
        const char       *name;  /**< the view                  */
        plane_fine_view_t v;     /**< what it shows             */
    } k_view[] = {
        { "on", { .page = PLANE_FINE_ON } },
        { "no-touch", { .page = PLANE_FINE_ON,
                        .why = PLANE_FINE_WHY_NO_TOUCH } },
        { "pushed", { .page = PLANE_FINE_ON,
                      .why = PLANE_FINE_WHY_PUSHED } },
        { "linkage", { .page = PLANE_FINE_LINKAGE } },
        { "up", { .page = PLANE_FINE_LINKAGE, .us = 6 } },
        { "limit", { .page = PLANE_FINE_LINKAGE, .us = -40 } },
        { "last", { .page = PLANE_FINE_LINKAGE, .us = 40, .left_s = 42u } },
        { "write", { .page = PLANE_FINE_WRITE, .at = 2u, .of = 4u } },
        { "check", { .page = PLANE_FINE_CHECK, .us = 6, .left_s = 42u } },
        { "over", { .page = PLANE_FINE_OVER } },
        { "goes-off", { .page = PLANE_FINE_OVER,
                        .power = SERVO_RUN_PW_GOING } },
        { "stays-on", { .page = PLANE_FINE_OVER,
                        .power = SERVO_RUN_PW_ON } },
        { "unread", { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_ENDED,
                      .held = PLANE_FINE_HELD_UNKNOWN,
                      .power = SERVO_RUN_PW_UNREAD } },
        { "back", { .page = PLANE_FINE_CHECK } },
        { "held-old", { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_ENDED,
                        .held = PLANE_FINE_HELD_OLD } },
        { "held-new", { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_ENDED,
                        .held = PLANE_FINE_HELD_NEW } },
        { "unknown", { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_ENDED,
                       .held = PLANE_FINE_HELD_UNKNOWN } },
        { "rudder", { .page = PLANE_FINE_ON } },
    };
    for (size_t i = 0u; i < sizeof(k_view) / sizeof(k_view[0]); ++i) {
        if (strcmp(what, k_view[i].name) != 0) {
            continue;
        }
        const bool off = k_view[i].v.page == (uint8_t)PLANE_FINE_ON
                         || (k_view[i].v.page == (uint8_t)PLANE_FINE_OVER
                             && k_view[i].v.power
                                    == (uint8_t)SERVO_RUN_PW_OFF);
        const bool on_page = k_view[i].v.page == (uint8_t)PLANE_FINE_ON;
        (void)rplane_pose_single(strcmp(what, "rudder") == 0
                                     ? "fifth-center" : "first-center");
        if (pb_on_node()) {
            pb.rows = strcmp(what, "unread") == 0 ? 2u : 3u;
            if (pb.rows == 2u) {
                srv_view_t gone = *srvn_screen_view();
                gone.fresh = gone.win_fresh = false;
                gone.link = (uint8_t)SRV_LINK_SCANNING;
                srvn_screen_set_view(&gone, 2000u);
            }
            (void)pb_node_rows(false);
        }
        pb.b.node_off = false;
        pb.b.step = (uint8_t)(on_page ? PLANE_STEP_FINE : PLANE_STEP_FINING);
        pb.res.code = strcmp(what, "unread") == 0 ? SERVO_RUN_C_NODE_LOST
                                                  : SERVO_RUN_C_STOP;
        pb.fine = k_view[i].v;
        pb.fine.step_us = 2u;
        pb.fine.most_us = 40u;
        pb.fine.phase = ui_servo_str(SERVO_STR_L_PH_WRITE);
        bench(!off, !off && pb.fine.page != (uint8_t)PLANE_FINE_WRITE
                        && pb.fine.page != (uint8_t)PLANE_FINE_OVER);
        return;
    }
    fprintf(stderr, "render_plane_fine: no view %s\n", what);
    exit(2);
}
