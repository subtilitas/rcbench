/**
 * @file
 * @brief PLANE's views for tools/render_ui.py (render_plane.h).
 *
 * The card is in memory (plane_card_rig.h): the glider DISCUS 3m on the
 * servo node RSN9 DISCUS with 5 of its 6 servos set, a motor plane and an
 * aerobatics plane on the bench, an F3F glider with all 12 positions, one
 * damaged file, and 9 servo folders.  The driver's requests run on it
 * between frames, as the logger task runs them, and every pose is taps.
 *
 * The steps of a batch, and the plane of a person's file, are in
 * render_plane_batch.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane.h"
#include "render_plane_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "link_pages_board.h"
#include "link_pages_prog.h"
#include "gm861.h"
#include "plane_card_rig.h"
#include "plane_file.h"
#include "plane_screen.h"
#include "prog_choice.h"
#include "rbmod_told.h"
#include "scanner_pane.h"
#include "settings.h"
#include "touch_types.h"
#include "ui_board.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/plane/plane_screen_test.h"

bool render_plane_view(const char *view)
{
    return strcmp(view, "plane") == 0 || strncmp(view, "plane-", 6) == 0;
}

/** @brief Frames with the card's requests run. */
void rplane_frames(int n)
{
    for (int i = 0; i < n; ++i) {
        pcard_frame();
        ui_router_tick(0.016f);
    }
}

void rplane_card_plane(const char *name, const plane_t *p)
{
    pcard_plane(name, p);
}

void rplane_card_dir(const char *path)
{
    pcard_dir(path);
}

void rplane_card_put(const char *path, const char *bytes, size_t n)
{
    pcard_put(path, bytes, n);
}

/** @brief A tap on the middle of a control, no frame after it. */
void rplane_press(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    if (gfx_rect_empty(r)) {
        fprintf(stderr, "render_plane: control %d %d does not show\n",
                (int)id, arg);
        return;
    }
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2) } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/** @brief A tap and what the card answers. */
void rplane_tap(plane_ctl_id_t id, int arg)
{
    rplane_press(id, arg);
    rplane_frames(3);
}

/** @brief A servo and its port. */
void rplane_fit(plane_t *p, plane_key_t key, const char *id, unsigned port)
{
    (void)plane_set_servo(p, key, id, NULL);
    (void)plane_set_port(p, key, port, NULL);
}

/** @brief Goals for a group. */
void rplane_goal(plane_t *p, plane_group_t g, unsigned up, unsigned down,
                 unsigned mm)
{
    const plane_goals_t o = { { (uint16_t)up, (uint16_t)down }, 10u, 5u,
                              (uint16_t)mm };
    (void)plane_set_goals(p, g, &o);
}

/** @brief The glider DISCUS 3m on the node, its rudder open. */
static void discus(plane_t *p)
{
    (void)plane_init(p, PLANE_GLIDER);
    (void)plane_set_node(p, NODE_ADDR, NODE_NAME);
    rplane_fit(p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
    rplane_fit(p, PLANE_K_FLAP_L1, "KST_X10-0000B", 2u);
    rplane_fit(p, PLANE_K_FLAP_R1, "KST_X10-0000C", 3u);
    rplane_fit(p, PLANE_K_AILERON_R1, "KST_X10-0000D", 4u);
    rplane_fit(p, PLANE_K_ELEVATOR_1, "KST_X08-0000E", PLANE_PORT_NONE);
    rplane_goal(p, PLANE_G_AILERONS, 200u, 120u, 45u);
    rplane_goal(p, PLANE_G_FLAPS, 80u, 450u, 48u);
}

/** @brief The card's planes and servos. */
static void fill_card(void)
{
    static plane_t p;
    pcard_fresh();
    discus(&p);
    pcard_plane("DISCUS 3m", &p);
    (void)plane_init(&p, PLANE_MOTOR);
    rplane_fit(&p, PLANE_K_AILERON_L1, "HITEC_D485-00011", 1u);
    rplane_fit(&p, PLANE_K_AILERON_R1, "HITEC_D485-00012", 2u);
    pcard_plane("Bixler", &p);
    (void)plane_init(&p, PLANE_AEROBATICS);
    pcard_plane("Extra 330 2m", &p);
    pcard_dir("Planes/Freestyler 5");
    static const char k_bad[] =
        "rcbench plane, format 1\ntype,glider\ntarget,banch\nend\n";
    pcard_put("Planes/Freestyler 5/plane.csv", k_bad, sizeof(k_bad) - 1u);
    (void)plane_init(&p, PLANE_GLIDER);
    (void)plane_set_count(&p, PLANE_ASK_AILERONS, 2u);
    (void)plane_set_count(&p, PLANE_ASK_FLAPS, 2u);
    (void)plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u);
    (void)plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_V);
    (void)plane_set_count(&p, PLANE_ASK_OTHERS, 4u);
    (void)plane_set_node(&p, NODE_ADDR, NODE_NAME);
    (void)plane_set_name(&p, PLANE_K_OTHER_1, "tow hook");
    pcard_plane("Prestige 3PK", &p);
    pcard_dir("Servos");
    static const char *const k_id[] = {
        "KST_X10-0000A", "KST_X10-0000B", "KST_X10-0000C", "KST_X10-0000D",
        "KST_X08-0000E", "KST_X08-0000F", "HITEC_D485-00011",
        "HITEC_D485-00012", "AGF_A20-00013",
    };
    for (size_t i = 0u; i < sizeof(k_id) / sizeof(k_id[0]); ++i) {
        char path[48];
        (void)snprintf(path, sizeof(path), "Servos/%s", k_id[i]);
        pcard_dir(path);
    }
    settings_set(SET_SCANNER_ENABLE, 1.0f);
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, NODE_ADDR);
    settings_set_text(SET_TEXT_SNODE_NAME, NODE_NAME);
}

/** @brief A plane of the list opened by its name. */
void rplane_open(const char *name)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    for (uint8_t i = 0u; i < n; ++i) {
        if (strcmp(e[i].name, name) == 0) {
            rplane_tap(PLANE_C_ROW, i);
        }
    }
}

/** @brief The plane of RCBENCH_PLANE_FILE and its name, for the pages that
 *         set a plane up; NULL without one. */
static const plane_t *s_file;
static const char *s_file_name;     /**< see s_file */

/** @brief A new plane of a type, named, at its counts; that of the file, where
 *         there is one. */
static void new_plane(plane_type_t type, const char *name)
{
    rplane_tap(PLANE_C_NEW, 0);
    if (s_file != NULL) {
        rplane_tap(PLANE_C_TYPE, (int)s_file->type);
        plane_ctl_set_name(s_file_name);
        for (int a = 0; a < (int)PLANE_ASK_COUNT; ++a) {
            (void)plane_set_count(plane_ctl_edit(), (plane_ask_t)a,
                                  s_file->count[a]);
        }
        if (s_file->target == (uint8_t)PLANE_ON_NODE) {
            (void)plane_set_node(plane_ctl_edit(), s_file->node_addr,
                                 s_file->node_name);
        }
        return;
    }
    rplane_tap(PLANE_C_TYPE, (int)type);
    if (name != NULL) {
        plane_ctl_set_name(name);
    }
}

/** @brief One of the type's own drawings, with every count at its most. */
static bool pose_type(const char *what)
{
    static const struct {
        const char  *name;   /**< the view's end */
        plane_type_t type;   /**< its type       */
        bool         create; /**< its drawing, else its questions */
    } k[] = {
        { "aero", PLANE_AEROBATICS, true },
        { "motor", PLANE_MOTOR, true },
        { "delta", PLANE_DELTA, true },
        { "heli", PLANE_HELICOPTER, true },
        { "table", PLANE_SERVOS, true },
        { "ask-aero", PLANE_AEROBATICS, false },
        { "ask-delta", PLANE_DELTA, false },
        { "ask-heli", PLANE_HELICOPTER, false },
        { "ask-table", PLANE_SERVOS, false },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        if (strcmp(what, k[i].name) != 0) {
            continue;
        }
        new_plane(k[i].type, "Test");
        plane_t *p = plane_ctl_edit();
        for (int a = 0; a < (int)PLANE_ASK_COUNT; ++a) {
            plane_range_t r;
            if (plane_ask(k[i].type, (plane_ask_t)a, &r)) {
                (void)plane_set_count(p, (plane_ask_t)a,
                                      (a == (int)PLANE_ASK_TAIL)
                                          ? (unsigned)PLANE_TAIL_T : r.max);
            }
        }
        if (k[i].create) {
            rplane_tap(PLANE_C_CREATE, 0);
        }
        return true;
    }
    return false;
}

void render_plane_pose(const char *view)
{
    if (!render_plane_view(view)) {
        return;
    }
    fill_card();
    const char *what = (view[5] == '-') ? view + 6 : "";
    if (strcmp(what, "nocard") == 0) {
        g_card.mounted = false;
    } else if (strcmp(what, "none") == 0) {
        pcard_fresh();
    }
    if (strcmp(what, "rbmod-port-wide") == 0) {
        static plane_t w;
        (void)plane_init(&w, PLANE_GLIDER);
        (void)plane_set_count(&w, PLANE_ASK_AILERONS, 2u);
        rplane_fit(&w, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
        rplane_fit(&w, PLANE_K_AILERON_L2, "KST_X10-0000B", 2u);
        rplane_fit(&w, PLANE_K_AILERON_R2, "KST_X10-0000C", 3u);
        rplane_fit(&w, PLANE_K_AILERON_R1, "KST_X10-0000D", 4u);
        pcard_plane("ASW 4Q", &w);
    }
    if (strcmp(what, "odd") == 0) {
        static const char k_new[] = "rcbench plane, format 2\nend\n";
        pcard_put("Planes/Freestyler 5/plane.csv", k_new, sizeof(k_new) - 1u);
        pcard_dir("Planes/a~1");
        pcard_dir("Planes/b~1");
    } else if (strcmp(what, "edit-select") == 0) {
        for (unsigned i = 0u; i < 96u; ++i) {
            char path[48];
            (void)snprintf(path, sizeof(path), "Servos/KST_X12-%05u", i);
            pcard_dir(path);
        }
    } else if (strcmp(what, "edit-unbound") == 0) {
        settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    }
    if (strncmp(what, "batch-", 6) != 0) {
        static plane_t p;
        s_file_name = rplane_file(&p);
        s_file = s_file_name != NULL ? &p : NULL;
        if (s_file != NULL && strncmp(what, "edit", 4) == 0) {
            pcard_plane(s_file_name, &p);
        }
    }
    const char *name = strncmp(what, "batch-node-", 11) == 0 ? rplane_node_plane()
                       : strncmp(what, "batch-", 6) == 0     ? rplane_batch_plane()
                                                             : NULL;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    rplane_frames(8);
    if (strncmp(what, "sum-", 4) == 0) {
        rplane_pose_sum(what + 4);
        plane_screen_invalidate();
        return;
    }
    if (strncmp(what, "batch-", 6) == 0) {
        rplane_pose_batch(what + 6, name);
        const size_t n = strlen(what);
        if (strcmp(what + n - 4u, "-end") == 0
            || strcmp(what, "batch-end-open") == 0) {
            rplane_tap(PLANE_C_VIEW, 1);        /* the END opens on SUMMARY */
        }
        plane_screen_invalidate();
        return;
    }
    if (pose_type(what)) {
        plane_screen_invalidate();
        return;
    }
    if (strcmp(what, "type") == 0) {
        rplane_tap(PLANE_C_NEW, 0);
    } else if (strcmp(what, "new") == 0) {
        new_plane(PLANE_GLIDER, "ASW 28");
    } else if (strcmp(what, "new-saving") == 0) {
        new_plane(PLANE_GLIDER, "ASW 28");
        rplane_press(PLANE_C_CREATE, 0);
        plane_screen_invalidate();
        return;
    } else if (strcmp(what, "new-target") == 0) {
        new_plane(PLANE_MOTOR, "ASW 28");
        rplane_tap(PLANE_C_TARGET, 0);
    } else if (strcmp(what, "new-name") == 0) {
        new_plane(PLANE_GLIDER, NULL);
        rplane_tap(PLANE_C_NAME, 0);
    } else if (strncmp(what, "full", 4) == 0) {
        rplane_open("Prestige 3PK");
        rplane_tap(PLANE_C_DOT, (int)PLANE_K_OTHER_1);
    } else if (strcmp(what, "rbmod-port-wide") == 0) {
        /* 4 ailerons on the carrier's ports, an IOmcu too old for them: each
         * row has its widest name and a reason under it. */
        ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
        rbmod_told();
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS - 1u);
        rplane_open("ASW 4Q");
        rplane_tap(PLANE_C_DOT, (int)PLANE_K_AILERON_R1);
        rplane_tap(PLANE_C_PORT, 0);
    } else if (strncmp(what, "rbmod", 5) == 0) {
        /* The bench's ports on the carrier, by their places. */
        ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
        rbmod_told();
        prog_choice_set_far_minor(LINK_MINOR_BOARD_REV);
        rplane_open("Bixler");
        rplane_tap(PLANE_C_DOT, (int)PLANE_K_AILERON_R1);
        if (strcmp(what, "rbmod-port") == 0) {
            rplane_tap(PLANE_C_PORT, 0);
        }
    } else if (strncmp(what, "edit", 4) == 0) {
        rplane_open(s_file != NULL ? s_file_name : "DISCUS 3m");
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_AILERON_R1));
    }
    if (strcmp(what, "full-name") == 0) {
        rplane_tap(PLANE_C_POS_NAME, 0);
    } else if (strcmp(what, "edit-saved") == 0 && s_file != NULL) {
        /* A port taken off and given again: there is something to save. */
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_ELEVATOR_1));
        const int port = plane_ctl_plane()->pos[rplane_at(PLANE_K_ELEVATOR_1)].port;
        rplane_tap(PLANE_C_PORT, 0);
        rplane_tap(PLANE_C_POP_ROW, 0);
        rplane_tap(PLANE_C_PORT, 0);
        rplane_tap(PLANE_C_POP_ROW, port);
        rplane_tap(PLANE_C_SAVE, 0);
    } else if (strcmp(what, "edit-saved") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_ELEVATOR_1));
        rplane_tap(PLANE_C_PORT, 0);
        rplane_tap(PLANE_C_POP_ROW, 5);
        rplane_tap(PLANE_C_SAVE, 0);
    } else if (strcmp(what, "edit-rudder") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_RUDDER_1));
    } else if (strcmp(what, "edit-scan") == 0) {
        const scanner_view_t ready = { .on = true, .state = GM861_READY,
                                       .baud = 9600u,
                                       .bad_zone = GM861_NO_ZONE };

        settings_set(SET_SCANNER_ENABLE, 1.0f);
        scanner_pane_set_view(&ready, 1000u);
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_RUDDER_1));
        rplane_tap(PLANE_C_SCAN, 0);
    } else if (strcmp(what, "edit-select") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_RUDDER_1));
        rplane_tap(PLANE_C_SELECT, 0);
        rplane_frames(3);
    } else if (strcmp(what, "edit-type") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_RUDDER_1));
        rplane_tap(PLANE_C_TYPE_ID, 0);
    } else if (strcmp(what, "edit-port") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_ELEVATOR_1));
        rplane_tap(PLANE_C_PORT, 0);
    } else if (strcmp(what, "edit-angles") == 0) {
        rplane_tap(PLANE_C_ANGLES, 0);
    } else if (strcmp(what, "edit-lose") == 0) {
        rplane_tap(PLANE_C_SURFACES, 0);
        rplane_tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
        rplane_tap(PLANE_C_CREATE, 0);
        rplane_tap(PLANE_C_SAVE, 0);
    } else if (strcmp(what, "edit-unplug") == 0) {
        rplane_tap(PLANE_C_SURFACES, 0);
        rplane_tap(PLANE_C_TARGET, 0);
        rplane_tap(PLANE_C_POP_ROW, 0);
    } else if (strncmp(what, "edit-page", 9) == 0) {
        rplane_tap(PLANE_C_SURFACES, 0);
        if (strcmp(what, "edit-page-name") == 0) {
            rplane_tap(PLANE_C_RENAME, 0);
        } else if (strcmp(what, "edit-page-delete") == 0) {
            rplane_tap(PLANE_C_DELETE, 0);
        }
    } else if (strcmp(what, "edit-hub") == 0) {
        rplane_tap(PLANE_C_PORT, 0);
        rplane_tap(PLANE_C_POP_ROW, 5);
        ui_router_goto(SCREEN_SERVO);
    } else if (strcmp(what, "edit-keypad") == 0) {
        rplane_tap(PLANE_C_ANGLES, 0);
        rplane_tap(PLANE_C_GOAL,
                 plane_goal_arg(PLANE_G_ELEVATORS, PLANE_CELL_UP));
    } else if (strcmp(what, "edit-leave") == 0
               || strcmp(what, "edit-changed") == 0) {
        rplane_tap(PLANE_C_DOT, (int)rplane_at(PLANE_K_ELEVATOR_1));
        rplane_tap(PLANE_C_PORT, 0);
        rplane_tap(PLANE_C_POP_ROW, 5);
        if (strcmp(what, "edit-leave") == 0) {
            (void)ui_router_home();
        } else {
            pcard_put("Planes/DISCUS 3m/plane.csv", "edited", 6u);
            rplane_tap(PLANE_C_SAVE, 0);
        }
    }
    rplane_frames(3);
    plane_screen_invalidate();
}
