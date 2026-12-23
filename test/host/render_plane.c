/**
 * @file render_plane.c
 * @brief PLANE's views for tools/render_ui.py (render_plane.h).
 *
 * The card is in memory (plane_card_rig.h): the glider DISCUS 3m on the
 * servo node RSN9 DISCUS with 5 of its 6 servos set, a motor plane and an
 * aerobatics plane on the bench, an F3F glider with all 12 positions, one
 * damaged file, and 9 servo folders.  The driver's requests run on it
 * between frames, as the logger task runs them, and every pose is taps.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane.h"

#include <stdio.h>
#include <string.h>

#include "plane_card_rig.h"
#include "plane_screen.h"
#include "settings.h"
#include "touch_types.h"
#include "ui_layout.h"
#include "ui_screen.h"

/** @brief The bound node's address. */
#define NODE_ADDR "A0:B1:C2:7F:3A:10 P"

bool render_plane_view(const char *view)
{
    return strcmp(view, "plane") == 0 || strncmp(view, "plane-", 6) == 0;
}

/** @brief Frames with the card's requests run. */
static void frames(int n)
{
    for (int i = 0; i < n; ++i) {
        pcard_frame();
        ui_router_tick(0.016f);
    }
}

/** @brief A tap on the middle of a control, no frame after it. */
static void press_part(plane_ctl_id_t id, int arg)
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
static void tap_part(plane_ctl_id_t id, int arg)
{
    press_part(id, arg);
    frames(3);
}

/** @brief A servo and its port. */
static void fit(plane_t *p, plane_key_t key, const char *id, unsigned port)
{
    (void)plane_set_servo(p, key, id, NULL);
    (void)plane_set_port(p, key, port, NULL);
}

/** @brief Goals for a group. */
static void goal(plane_t *p, plane_group_t g, unsigned up, unsigned down,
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
    (void)plane_set_node(p, NODE_ADDR, "RSN9 DISCUS");
    fit(p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
    fit(p, PLANE_K_FLAP_L1, "KST_X10-0000B", 2u);
    fit(p, PLANE_K_FLAP_R1, "KST_X10-0000C", 3u);
    fit(p, PLANE_K_AILERON_R1, "KST_X10-0000D", 4u);
    fit(p, PLANE_K_ELEVATOR_1, "KST_X08-0000E", PLANE_PORT_NONE);
    goal(p, PLANE_G_AILERONS, 200u, 120u, 45u);
    goal(p, PLANE_G_FLAPS, 80u, 450u, 48u);
}

/** @brief The card's planes and servos. */
static void fill_card(void)
{
    static plane_t p;
    pcard_fresh();
    discus(&p);
    pcard_plane("DISCUS 3m", &p);
    (void)plane_init(&p, PLANE_MOTOR);
    fit(&p, PLANE_K_AILERON_L1, "HITEC_D485-00011", 1u);
    fit(&p, PLANE_K_AILERON_R1, "HITEC_D485-00012", 2u);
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
    (void)plane_set_node(&p, NODE_ADDR, "RSN9 DISCUS");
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
    settings_set_text(SET_TEXT_SNODE_NAME, "RSN9 DISCUS");
}

/** @brief A plane of the list opened by its name. */
static void open_plane(const char *name)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    for (uint8_t i = 0u; i < n; ++i) {
        if (strcmp(e[i].name, name) == 0) {
            tap_part(PLANE_C_ROW, i);
        }
    }
}

/** @brief A new plane of a type, named, at its counts. */
static void new_plane(plane_type_t type, const char *name)
{
    tap_part(PLANE_C_NEW, 0);
    tap_part(PLANE_C_TYPE, (int)type);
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
            tap_part(PLANE_C_CREATE, 0);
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
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(8);
    if (pose_type(what)) {
        plane_screen_invalidate();
        return;
    }
    if (strcmp(what, "type") == 0) {
        tap_part(PLANE_C_NEW, 0);
    } else if (strcmp(what, "new") == 0) {
        new_plane(PLANE_GLIDER, "ASW 28");
    } else if (strcmp(what, "new-saving") == 0) {
        new_plane(PLANE_GLIDER, "ASW 28");
        press_part(PLANE_C_CREATE, 0);
        plane_screen_invalidate();
        return;
    } else if (strcmp(what, "new-target") == 0) {
        new_plane(PLANE_MOTOR, "ASW 28");
        tap_part(PLANE_C_TARGET, 0);
    } else if (strcmp(what, "new-name") == 0) {
        new_plane(PLANE_GLIDER, NULL);
        tap_part(PLANE_C_NAME, 0);
    } else if (strncmp(what, "full", 4) == 0) {
        open_plane("Prestige 3PK");
        tap_part(PLANE_C_DOT, (int)PLANE_K_OTHER_1);
    } else if (strncmp(what, "edit", 4) == 0) {
        open_plane("DISCUS 3m");
        tap_part(PLANE_C_DOT, (int)PLANE_K_AILERON_R1);
    }
    if (strcmp(what, "full-name") == 0) {
        tap_part(PLANE_C_POS_NAME, 0);
    } else if (strcmp(what, "edit-saved") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_ELEVATOR_1);
        tap_part(PLANE_C_PORT, 0);
        tap_part(PLANE_C_POP_ROW, 5);
        tap_part(PLANE_C_SAVE, 0);
    } else if (strcmp(what, "edit-rudder") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_RUDDER_1);
    } else if (strcmp(what, "edit-scan") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_RUDDER_1);
        tap_part(PLANE_C_SCAN, 0);
    } else if (strcmp(what, "edit-select") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_RUDDER_1);
        tap_part(PLANE_C_SELECT, 0);
        frames(3);
    } else if (strcmp(what, "edit-type") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_RUDDER_1);
        tap_part(PLANE_C_TYPE_ID, 0);
    } else if (strcmp(what, "edit-port") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_ELEVATOR_1);
        tap_part(PLANE_C_PORT, 0);
    } else if (strcmp(what, "edit-angles") == 0) {
        tap_part(PLANE_C_ANGLES, 0);
    } else if (strcmp(what, "edit-lose") == 0) {
        tap_part(PLANE_C_SURFACES, 0);
        tap_part(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
        tap_part(PLANE_C_CREATE, 0);
        tap_part(PLANE_C_SAVE, 0);
    } else if (strcmp(what, "edit-unplug") == 0) {
        tap_part(PLANE_C_SURFACES, 0);
        tap_part(PLANE_C_TARGET, 0);
        tap_part(PLANE_C_POP_ROW, 0);
    } else if (strcmp(what, "edit-hub") == 0) {
        tap_part(PLANE_C_PORT, 0);
        tap_part(PLANE_C_POP_ROW, 5);
        ui_router_goto(SCREEN_SERVO);
    } else if (strcmp(what, "edit-keypad") == 0) {
        tap_part(PLANE_C_ANGLES, 0);
        tap_part(PLANE_C_GOAL,
                 plane_goal_arg(PLANE_G_ELEVATORS, PLANE_CELL_UP));
    } else if (strcmp(what, "edit-leave") == 0
               || strcmp(what, "edit-changed") == 0) {
        tap_part(PLANE_C_DOT, (int)PLANE_K_ELEVATOR_1);
        tap_part(PLANE_C_PORT, 0);
        tap_part(PLANE_C_POP_ROW, 5);
        if (strcmp(what, "edit-leave") == 0) {
            (void)ui_router_home();
        } else {
            pcard_put("Planes/DISCUS 3m/plane.csv", "edited", 6u);
            tap_part(PLANE_C_SAVE, 0);
        }
    }
    frames(3);
    plane_screen_invalidate();
}
