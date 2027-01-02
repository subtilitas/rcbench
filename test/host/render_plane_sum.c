/**
 * @file
 * @brief SUMMARY of a batch for tools/render_ui.py (render_plane_int.h): the
 *        END of each kind of run posed with its rows, and a batch read off
 *        the card.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane_int.h"

#include <stdio.h>
#include <string.h>

#include "plane_screen.h"

/* Last: PLANE's own state, posed for the END. */
#include "../../shared/ui/plane/plane_sum_int.h"

/** @brief The glider with every servo it can have, 16, on the bench, or on a
 *         servo node.  @param node the node  @return its name */
static const char *full_plane(bool node)
{
    static plane_t p;
    static const uint8_t k_most[][2] = {
        { PLANE_ASK_AILERONS, 2u }, { PLANE_ASK_FLAPS, 2u },
        { PLANE_ASK_AIRBRAKES, 1u }, { PLANE_ASK_OTHERS, 4u },
    };
    (void)plane_init(&p, PLANE_GLIDER);
    for (size_t i = 0u; i < sizeof(k_most) / sizeof(k_most[0]); ++i) {
        (void)plane_set_count(&p, (plane_ask_t)k_most[i][0], k_most[i][1]);
    }
    if (node) {
        (void)plane_set_node(&p, NODE_ADDR, NODE_NAME);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&p, keys);
    for (size_t i = 0u; i < n; ++i) {
        char id[SERVO_ID_SIZE];
        (void)snprintf(id, sizeof(id), "KST_X10-%05u", (unsigned)(i + 11u));
        rplane_fit(&p, keys[i], id,
                   i < (node ? 9u : 4u) ? (unsigned)i + 1u : PLANE_PORT_NONE);
    }
    (void)plane_set_name(&p, PLANE_K_OTHER_1, "tow hook");
    for (unsigned g = 0u; g < PLANE_GROUPS; ++g) {
        rplane_goal(&p, (plane_group_t)g, 200u, 120u, 45u);
    }
    rplane_card_plane("Prestige 3PK", &p);
    return "Prestige 3PK";
}

/** @brief A row with figures of its own for every position, all passed.
 *  @param run the kind of run */
static void fill(plane_run_t run)
{
    plane_t *p = plane_ctl_edit();
    const bool node = p->target == (uint8_t)PLANE_ON_NODE;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_row_t *r = &plane_ctl_batch()->row[keys[i]];
        const int v = (int)i;
        const bool mirror = i % 2u != 0u;
        if (p->pos[keys[i]].servo[0] == '\0'
            || !plane_batch_takes(p, keys[i], run)) {
            continue;
        }
        (void)plane_set_result(p, keys[i], PLANE_PASSED, "");
        memcpy(r->servo, p->pos[keys[i]].servo, sizeof(r->servo));
        r->state = PLANE_PASSED;
        r->port = p->pos[keys[i]].port;
        r->own = node;
        r->way = plane_group(keys[i]) != PLANE_G_NONE ? (mirror ? 2u : 1u)
                                                      : 0u;
        r->idle = !node;
        r->idle_ma = (uint16_t)(46 + v);
        r->ident = (servo_ident_t){ .known = true, .family = 0u };
        (void)snprintf(r->run, sizeof(r->run), "%s_0%02d.csv",
                       run == PLANE_RUN_RUDDER_AUTO ? "rudder auto"
                       : run == PLANE_RUN_LIMIT_RUN ? "limit run"
                                                    : "automatic test", v);
        if (run == PLANE_RUN_TEST) {
            r->travel_ms = (uint16_t)(node ? 0 : 142 + 7 * v);
            r->hold_ma = (uint16_t)(280 + 13 * v);
            r->peak_ma = (uint16_t)(1240 + 31 * v);
            continue;
        }
        r->ends = true;
        r->bound = 1u;
        r->end_us[0] = (uint16_t)(1000 + 12 * v);
        r->end_us[1] = (uint16_t)(2000 - 9 * v);
        r->free_ma[0] = (uint16_t)(112 + v);
        r->free_ma[1] = (uint16_t)(118 + v);
        if (run == PLANE_RUN_RUDDER_AUTO) {
            r->throws = r->goals_known = r->line = true;
            r->line_ddeg = (int16_t)(12 + v);
            (void)plane_goals(p, plane_group(keys[i]), &r->goals);
            const int up = (int)r->goals.throw_ddeg[0] + v % 5 - 2;
            const int down = -((int)r->goals.throw_ddeg[1] + v % 4 - 1);
            r->throw_ddeg[0] = (int16_t)(mirror ? down : up);
            r->throw_ddeg[1] = (int16_t)(mirror ? up : down);
            /* The outer ailerons' levers are off, the others fit. */
            const bool off = i < 4u
                             && plane_group(keys[i]) == PLANE_G_AILERONS;
            r->used_pct[0] = (uint16_t)(off ? 44u : 88u);
            r->used_pct[1] = (uint16_t)(off ? 40u : 84u);
            r->arm_x10 = (uint8_t)(off ? 5u : 0u);
            r->horn_x10 = (uint8_t)(off ? 20u : 0u);
        }
    }
}

/** @brief A position's result.  @param key it  @param st its state
 *  @param code why  @return its row */
static plane_row_t *result(plane_key_t key, plane_state_t st, uint16_t code)
{
    plane_row_t *r = &plane_ctl_batch()->row[key];
    (void)plane_set_result(plane_ctl_edit(), key, st, "");
    r->state = (uint8_t)st;
    r->code = code;
    return r;
}

/** @brief What is wrong in a batch: a throw out of its tolerance, a side open,
 *         one skipped. */
static void spoil(plane_run_t run)
{
    plane_row_t *r = result(PLANE_K_AILERON_R1, PLANE_FAILED,
                            run == PLANE_RUN_TEST ? 318u
                            : run == PLANE_RUN_LIMIT_RUN ? 309u : 316u);
    if (run == PLANE_RUN_RUDDER_AUTO) {
        r->throw_ddeg[0] = -104;
        r->throw_ddeg[1] = 191;
        plane_ctl_batch()->row[PLANE_K_FLAP_L1].line = false;
    }
    r = result(PLANE_K_RUDDER_1, PLANE_OPEN, 0u);
    memset(r, 0, sizeof(*r));
    memcpy(r->servo, plane_ctl_plane()->pos[PLANE_K_RUDDER_1].servo,
           sizeof(r->servo));
    if (run == PLANE_RUN_LIMIT_RUN) {
        r = result(PLANE_K_FLAP_R1, PLANE_PASSED, 0u);
        r->bound = 2u;
        r->bind_us[0] = 1108u;
        r->way = 0u;
    }
    if (run == PLANE_RUN_TEST) {
        plane_ctl_batch()->row[PLANE_K_FLAP_R1].idle_ma = 431u;
        plane_ctl_batch()->row[PLANE_K_FLAP_L2].supply_dv = 74u;
    }
}

/** @brief A LIMIT RUN that searches: every servo free, or one that binds, one
 *         skipped, or one that answered no programmer, or none with angles.
 *  @param what which */
static void search(const char *what)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(plane_ctl_plane(), keys);
    plane_ctl_batch()->writes = false;
    for (size_t i = 0u; i < n; ++i) {
        (void)result(keys[i], PLANE_FREE, 0u);
    }
    if (strncmp(what, "-silent", 7) == 0) {
        for (size_t i = 0u; i < n; ++i) {
            plane_ctl_batch()->row[keys[i]].no_angles = true;
        }
    } else if (strcmp(what, "-binds") == 0) {
        plane_row_t *r = result(PLANE_K_AILERON_R1, PLANE_BINDS, 0u);
        r->bound = 4u;
        r->bind_us[0] = 1108u;
        r->bind_us[1] = 1893u;
    } else if (strcmp(what, "-skipped") == 0) {
        (void)result(PLANE_K_AILERON_R1, PLANE_SKIPPED, 0u);
    } else if (strcmp(what, "-unread") == 0) {
        plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_AILERON_R1];
        r->ident = (servo_ident_t){ 0 };
        r->bound = 0u;
    }
}

/** @brief A new batch of a kind of run at its END, the driver standing still.
 *  @param run the kind */
static void at_end(plane_run_t run)
{
    rplane_tap(PLANE_C_BATCH, 0);
    rplane_tap(PLANE_C_RUN, (int)run);
    rplane_tap(PLANE_C_START, 0);
    rplane_frames(6);
    pb.on = false;
    plane_ctl_batch()->writes = run != PLANE_RUN_TEST;
    fill(run);
    pb.b.step = (uint8_t)PLANE_STEP_END;
    pb.b.key = PLANE_K_NONE;
}

/** @brief A batch's file on the card and its page.  @param now whether it is
 *         the plane's last  @param name the plane */
static void off_the_card(bool now, const char *name)
{
    static char text[PLANE_BATCH_MAX + 1u];
    plane_batch_data_t *d = plane_ctl_batch();
    char path[PLANE_BATCH_PATH_SIZE];
    d->number = 1u;
    const size_t n = plane_batch_format(plane_ctl_plane(), d, text,
                                        sizeof(text));
    (void)plane_batch_path(path, sizeof(path), name, d->number);
    rplane_card_put(path, text, n);
    if (now) {
        /* Since then another servo, and other angles. */
        (void)plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_R1,
                              "KST_X10-000ZZ", NULL);
        const plane_goals_t g = { { 250u, 120u }, 10u, 5u, 45u };
        (void)plane_set_goals(plane_ctl_edit(), PLANE_G_FLAPS, &g);
    } else {
        plane_ctl_edit()->batch = 4u;
    }
    ps_open(d->number);
    rplane_frames(4);
}

void rplane_pose_sum(const char *what)
{
    const bool node = strncmp(what, "node-", 5) == 0;
    const char *view = node ? what + 5 : what;
    static const struct { const char *name; plane_run_t run; } k_run[] = {
        { "rauto", PLANE_RUN_RUDDER_AUTO }, { "limit", PLANE_RUN_LIMIT_RUN },
        { "test", PLANE_RUN_TEST },
    };
    plane_run_t run = PLANE_RUN_RUDDER_AUTO;
    for (size_t i = 0u; i < sizeof(k_run) / sizeof(k_run[0]); ++i) {
        const size_t n = strlen(k_run[i].name);
        if (strncmp(view, k_run[i].name, n) == 0) {
            run = k_run[i].run;
            view += n;
        }
    }
    const char *name = full_plane(node);
    rplane_frames(3);
    plane_ctl_ask_list();
    rplane_frames(3);
    rplane_open(name);
    at_end(run);
    if (strncmp(view, "-fail", 5) == 0) {
        spoil(run);
        view += 5;
    } else if (strncmp(view, "-restore", 8) == 0) {
        plane_row_t *r = result(PLANE_K_AILERON_R1, PLANE_FAILED,
                            run == PLANE_RUN_TEST ? 318u
                            : run == PLANE_RUN_LIMIT_RUN ? 309u : 308u);
        r->restore[0] = 120u;
        r->restore[1] = 118u;
        /* More that owe one: both of a pair, and a single servo. */
        plane_ctl_batch()->row[PLANE_K_FLAP_L1].restore[0] = 120u;
        plane_ctl_batch()->row[PLANE_K_FLAP_R1].restore[0] = 120u;
        plane_ctl_batch()->row[PLANE_K_RUDDER_1].restore[0] = 120u;
        view += 8;
    } else if (strncmp(view, "-format-1", 9) == 0) {
        plane_ctl_batch()->row[PLANE_K_AILERON_R1].line = false;
        plane_ctl_batch()->row[PLANE_K_AILERON_R1].line_unknown = true;
        view += 9;
    } else if (strcmp(view, "-old") == 0 || strcmp(view, "-since") == 0) {
        off_the_card(strcmp(view, "-since") == 0, name);
        return;
    } else if (strcmp(view, "-since-one") == 0) {
        off_the_card(true, name);
        rplane_press(PLANE_C_SUM_ROW, 0);
        return;
    } else if (strcmp(view, "-missing") == 0) {
        ps_open(9u);
        rplane_frames(4);
        return;
    }
    if (strcmp(view, "-free") == 0 || strcmp(view, "-binds") == 0
        || strcmp(view, "-skipped") == 0) {
        search(view);
        return;
    }
    if (strcmp(view, "-silent") == 0) {
        search(view);
        return;
    }
    if (strcmp(view, "-unread") == 0 || strcmp(view, "-silent-one") == 0) {
        search(view);
        rplane_press(PLANE_C_SUM_ROW, 0);
        return;
    }
    if (strcmp(view, "-rail") == 0) {
        plane_ctl_batch()->row[PLANE_K_AILERON_L1].idle = false;
        rplane_press(PLANE_C_SUM_ROW, 0);
        return;
    }
    if (strcmp(view, "-volt") == 0) {
        rplane_press(PLANE_C_SUM_ROW, 3);
        return;
    }
    if (strcmp(view, "-one") == 0) {
        rplane_press(PLANE_C_SUM_ROW, 0);
    } else if (strcmp(view, "-line") == 0) {
        rplane_press(PLANE_C_SUM_ROW, 2);
    } else if (strcmp(view, "-list") == 0) {
        rplane_press(PLANE_C_VIEW, 1);
    }
}
