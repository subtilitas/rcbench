/**
 * @file render_plane_batch.c
 * @brief The steps of PLANE's batch for tools/render_ui.py
 *        (render_plane_int.h).
 *
 * The steps are posed with the driver standing still: PLANE's own state is
 * set, no run stands behind a picture.
 *
 * The batch's views take another plane from the file that the environment
 * variable RCBENCH_PLANE_FILE names, a plane.csv in a folder of its name:
 *
 *     RCBENCH_PLANE_FILE="$PWD/Planes/My plane/plane.csv" \
 *         python3 tools/render_ui.py -o out.png plane-batch-ready
 *
 * With it the views plane-new, plane-new-name and plane-edit... show that
 * plane too, each PASSED its own angles.  The views first-, last- and fifth-
 * show the first servo of the batch, the last one run alone, and the last one
 * after the others; a servo without a port is on port 1.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plane_file.h"
#include "plane_screen.h"
#include "port_ref.h"
#include "settings.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"

/* Last: PLANE's own state, posed for the steps of a batch. */
#include "../../shared/ui/plane/plane_batch_int.h"
#include "../../shared/ui/servo_run_int.h"
#include "outputs.h"
#include "prog_choice.h"
#include "servo_rudder_auto.h"
#include "servo_limit_state.h"
#include "servo_limrun.h"
#include "servo_node_prep.h"
#include "servo_run.h"
#include "servo_screen.h"
#include "srv_bond.h"
#include "srvn_screen.h"
#include "ui_board.h"

/** @brief The positions the poses name, on the plane of a file; without one
 *         each is itself. */
static struct {
    bool        on;     /**< the plane is a file's */
    plane_key_t to[6];  /**< for k_posed's */
} s_map;

/** @brief The positions the poses name. */
static const plane_key_t k_posed[6] = {
    PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_ELEVATOR_1,
    PLANE_K_RUDDER_1, PLANE_K_ELEVATOR_2, PLANE_K_OTHER_1,
};

/** @brief The position a pose's @p key stands for on the plane shown. */
plane_key_t rplane_at(plane_key_t key)
{
    for (size_t i = 0u; s_map.on && i < 6u; ++i) {
        if (k_posed[i] == key) {
            return s_map.to[i];
        }
    }
    return key;
}

/** @brief The plane of the file RCBENCH_PLANE_FILE names, a plane.csv; its
 *         folder is its name.  Its servos in the batch's order stand for the
 *         poses' positions.
 *  @return the name; NULL without a file, or for one that does not read */
const char *rplane_file(plane_t *p)
{
    static char text[PLANE_FILE_MAX + 1u];
    static char name[FM_NAME_BUF];
    static plane_t work;
    const char *path = getenv("RCBENCH_PLANE_FILE");
    FILE *f = (path != NULL && path[0] != '\0') ? fopen(path, "rb") : NULL;
    if (f == NULL) {
        return NULL;
    }
    const size_t n = fread(text, 1u, sizeof(text) - 1u, f);
    (void)fclose(f);
    const plane_file_res_t r = plane_file_parse(text, n, p, &work);
    if (r.err != PLANE_FILE_OK) {
        fprintf(stderr, "render_plane: %s: line %u, error %d\n", path,
                (unsigned)r.line, (int)r.err);
        return NULL;
    }
    const char *end = strrchr(path, '/');
    const char *from = end;
    while (from != NULL && from > path && from[-1] != '/') {
        --from;
    }
    (void)snprintf(name, sizeof(name), "%.*s",
                   (end != NULL && end > from) ? (int)(end - from) : 5,
                   (end != NULL && end > from) ? from : "Plane");
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t have = plane_list(p, keys);
    p->run = (uint8_t)PLANE_RUN_NONE;   /* the poses start their own batch */
    p->batch = 0u;
    for (size_t i = 0u; i < have; ++i) {
        (void)plane_set_result(p, keys[i], PLANE_OPEN, "");
    }
    size_t to = 0u;
    s_map.on = true;
    for (size_t i = 0u; i < 6u; ++i) {
        s_map.to[i] = PLANE_K_NONE;
    }
    const size_t run = plane_batch_order(p, PLANE_RUN_LIMIT_RUN,
                                         PLANE_NODE_PORTS, keys);
    for (size_t i = 0u; i < run; ++i) {
        char dir[48];
        (void)snprintf(dir, sizeof(dir), "Servos/%s", p->pos[keys[i]].servo);
        rplane_card_dir(dir);
        if (to < 6u) {
            s_map.to[to++] = keys[i];
        }
    }
    if (to == 0u) {
        fprintf(stderr, "render_plane: %s: no servo on it\n", path);
        s_map.on = false;
        return NULL;
    }
    for (; to < 5u; ++to) {
        s_map.to[to] = s_map.to[0]; /* a pose names 5; the 6th is left out */
    }
    if (p->target == (uint8_t)PLANE_ON_NODE) {
        settings_set_text(SET_TEXT_SNODE_ADDR, p->node_addr);
        settings_set_text(SET_TEXT_SNODE_NAME, p->node_name);
    }
    return name;
}

/** @brief The batch's plane: a file's, or a motor plane with 5 servos on 4
 *         ports.  @return its name */
const char *rplane_batch_plane(void)
{
    static plane_t p;
    const char *name = rplane_file(&p);
    if (name != NULL) {
        rplane_card_plane(name, &p);
        return name;
    }
    (void)plane_init(&p, PLANE_MOTOR);
    (void)plane_set_count(&p, PLANE_ASK_FLAPS, 0u);
    (void)plane_set_count(&p, PLANE_ASK_ELEVATORS, 2u);
    (void)plane_set_count(&p, PLANE_ASK_OTHERS, 1u);
    (void)plane_set_name(&p, PLANE_K_OTHER_1, "tow hook");
    rplane_fit(&p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
    rplane_fit(&p, PLANE_K_AILERON_R1, "KST_X10-0000B", 2u);
    rplane_fit(&p, PLANE_K_ELEVATOR_1, "KST_X08-0000E", 3u);
    rplane_fit(&p, PLANE_K_ELEVATOR_2, "BLUE_B5-00031", PLANE_PORT_NONE);
    rplane_fit(&p, PLANE_K_RUDDER_1, "HITEC_D485-00011", 4u);
    rplane_fit(&p, PLANE_K_OTHER_1, "KST_X08-0000F", PLANE_PORT_NONE);
    rplane_goal(&p, PLANE_G_AILERONS, 200u, 120u, 45u);
    rplane_goal(&p, PLANE_G_ELEVATORS, 180u, 180u, 50u);
    rplane_goal(&p, PLANE_G_RUDDERS, 250u, 250u, 80u);
    rplane_card_plane("Bixler", &p);
    return "Bixler";
}

/** @brief 10s of the port's meter: a servo that moves now and then. */
static void feed_meter(void)
{
    servo_screen_source(SERVO_SOURCE_INA3221, 2u);
    for (uint32_t i = 0u; i < 200u; ++i) {
        const int16_t ma = (int16_t)(90 + ((i / 24u) % 2u) * 260
                                     + (int)(i * 37u % 40u));
        const sense_link_win_t w = {
            .number = (uint16_t)(i + 1u), .current = true, .voltage = true,
            .mean_ma = ma, .max_ma = ma, .min_ma = ma, .mean_mv = 5010u,
            .min_mv = 5000u, .taken_ms = 1000u + i * 50u, .stamped = true,
        };
        servo_screen_clock(w.taken_ms);
        servo_screen_window(&w, SERVO_SOURCE_INA3221, 2u);
    }
}

/** @brief A READY row that is met. */
static void row_ok(const char *label, const char *value)
{
    pb_check_t *r = &pb.row[pb.rows++];
    memset(r, 0, sizeof(*r));
    r->label = label;
    (void)snprintf(r->value, sizeof(r->value), "%s", value);
}

/** @brief The goals of the position shown, as READY has them. */
static void goals_text(char *out, size_t n)
{
    plane_goals_t g;
    memset(&g, 0, sizeof(g));
    (void)plane_goals(plane_ctl_plane(), plane_group(pb.b.key), &g);
    (void)snprintf(out, n, "%u.%u° / %u.%u°", g.throw_ddeg[0] / 10u,
                   g.throw_ddeg[0] % 10u, g.throw_ddeg[1] / 10u,
                   g.throw_ddeg[1] % 10u);
}

/** @brief The first row's ports: those CENTER ALL holds, or the one servo's. */
static void ports_row(void)
{
    char *out = pb.row[0].value;
    size_t n = 0u;
    out[0] = '\0';
    for (unsigned i = 0u; i < pb.b.ports; ++i) {
        const plane_key_t key = pb.b.at[i];
        if (key < PLANE_KEYS && (pb.b.all ? pb.b.waits[key]
                                          : key == pb.b.key)) {
            char port[8];
            (void)pl_port_text(plane_ctl_plane(), i + 1u, port, sizeof(port));
            n += (size_t)snprintf(out + n, sizeof(pb.row[0].value) - n,
                                  "%s%s", n > 0u ? " " : "", port);
        }
    }
}

/** @brief The rows of a bench that is ready. */
static void rows_ok(bool ready)
{
    pb.rows = 0u;
    pb.set = true;
    row_ok(TR(PL_PORT), "");
    ports_row();
    const uint8_t run = plane_ctl_plane()->run;
    /* SUPPLY has the green row's place at the bench's CENTER and before
     * RUDDER AUTO. */
    if (pb_on_node() || (ready && run != (uint8_t)PLANE_RUN_RUDDER_AUTO)) {
        row_ok(TR(PB_L_CARD), TR(SET_SAVED));
    }
    row_ok(TR(PB_L_PULSE), "1000/1500/2000us");
    if (!pb_on_node() || (ready && run == (uint8_t)PLANE_RUN_TEST)) {
        row_ok(TR(PB_L_SUPPLY), ready && run == (uint8_t)PLANE_RUN_TEST
                                    ? "4.8/6.0/5.0-3.0V" : "5.0V");
    }
    if (ready && plane_ctl_plane()->run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        const plane_learned_t *l = pb_way_now();
        char way[32], buf[16], goals[32];
        (void)snprintf(way, sizeof(way), "1000us: %s",
                       pb_label(PLANE_C_WAY, l->at_1000us, buf, sizeof(buf)));
        goals_text(goals, sizeof(goals));
        row_ok(TR(PL_ANGLES_ONE), goals);
        row_ok(TR(PB_L_WAY), l->known ? way : TR(PB_WAY_ASKS));
        row_ok(TR(RDY_ANGLE), "0.3°");
    }
}

/** @brief The card's row back in, red. */
static void card_bad(void)
{
    memmove(&pb.row[2], &pb.row[1],
            (size_t)(pb.rows - 1u) * sizeof(pb.row[0]));
    ++pb.rows;
    pb.row[1].label = TR(PB_L_CARD);
    pb.row[1].bad = true;
}

/** @brief Results of positions behind the one shown. */
static void result_at(plane_key_t key, plane_state_t st, int t0, int t1,
                      uint16_t code)
{
    if (key >= PLANE_KEYS) {
        return;                 /* the plane of a file has fewer servos */
    }
    plane_row_t *r = &plane_ctl_batch()->row[key];
    plane_goals_t g;
    if (s_map.on && plane_goals(plane_ctl_plane(), plane_group(key), &g)) {
        /* A file's plane reaches its own angles, within 0.2°. */
        const int up = (int)g.throw_ddeg[0] + (int)key % 3 - 1;
        const int down = -((int)g.throw_ddeg[1] + (int)(key + 1) % 3 - 1);
        t0 = t0 < 0 ? down : up;
        t1 = t0 < 0 ? up : down;
    }
    (void)plane_set_result(plane_ctl_edit(), key, st, "");
    r->throws = st == PLANE_PASSED;
    r->throw_ddeg[0] = (int16_t)t0;
    r->throw_ddeg[1] = (int16_t)t1;
    r->ends = true;
    r->end_us[0] = 1000u;
    r->end_us[1] = 2000u;
    r->idle = true;
    r->idle_ma = 46u;
    r->state = (uint8_t)st;
    r->code = code;
    r->bound = 1u;
}

/** @brief Which way a surface goes, as a run before learned it. */
static void way_known(plane_key_t key, uint8_t at_1000us)
{
    const plane_learned_t l = { .known = true,
                                .at_1000us = at_1000us };
    (void)plane_set_learned(plane_ctl_edit(), key, &l);
}

/** @brief The batch has NARROW 760: its row, amber. */
static void narrow_row(void)
{
    pb_check_t *r = &pb.row[0];
    while (r->label != TR(PB_L_PULSE)) {
        ++r;
    }
    plane_ctl_batch()->pulses = (uint8_t)PLANE_PULSES_NARROW;
    r->warn = true;
    (void)pb_pulse_text((uint8_t)PLANE_PULSES_NARROW, r->value,
                        sizeof(r->value));
    (void)snprintf(r->why, sizeof(r->why), TR(PB_PULSE_WHY),
                   TR(PB_PU_NARROW));
}

/** @brief On a servo node: what the hold switches on there, and the card's row
 *         out for its reason, as READY leaves it out. */
static void node_rows(void)
{
    if (!pb_on_node()) {
        return;
    }
    if (pb.rows > 5u) {
        --pb.rows;
        memmove(&pb.row[1], &pb.row[2],
                (size_t)(pb.rows - 1u) * sizeof(pb.row[0]));
    }
    (void)pb_node_rows(pb.b.all);
}

static void node_view(bool accepted, bool no_hold);

/** @brief LIMIT RUN at its question on the low end, 21% of the travel, the
 *         supply off.
 *  @param what near; near-going before its reading says so, near-stays on a
 *         supply no session switches, near-node on a servo node by its own
 *         card, near-grant by the panel's hold */
static void end_asked(const char *what)
{
    servo_limrun_t *r = limit_state();
    plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
    plane_ctl_batch()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
    for (uint32_t i = 200u; i < 260u; ++i) {
        const sense_link_win_t w = {
            .number = (uint16_t)(i + 1u), .current = true, .voltage = true,
            .taken_ms = 1000u + i * 50u, .stamped = true,
        };
        servo_screen_clock(w.taken_ms);
        servo_screen_window(&w, SERVO_SOURCE_INA3221, 2u);
    }
    memset(r, 0, sizeof(*r));
    r->state = SERVO_LIMRUN_RUNNING;
    r->phase = SERVO_LIMRUN_PH_ASK_END;
    r->ask.kind = (uint8_t)SERVO_ASK_END;
    r->need[SERVO_LIMRUN_LO] = r->need[SERVO_LIMRUN_HI] = true;
    const char *sup = what + 4;
    r->off_seen = strcmp(sup, "-going") != 0;
    r->own_off = strcmp(sup, "-stays") != 0;
    const bool grant = strcmp(sup, "-grant") == 0;
    if (grant || strcmp(sup, "-node") == 0) {
        node_view(true, grant);
        settings_lend_end();
        (void)settings_lend(SET_SERVO_TARGET,
                            (float)PORT_REF_TARGET_NODE_FIRST);
    }
    if (grant) {
        static const servo_run_cfg_t k_cfg = {
            .kind = SERVO_RUN_LIMIT, .node = true, .port = 1u,
        };
        srn_go_begin(&k_cfg);
    }
    r->end[SERVO_LIMRUN_LO] = (servo_limrun_end_t){
        .asked = SERVO_LIMRUN_END_WAITS, .judged = true, .pct = 21u,
        .us = 1402u, .value = 32u, .of = 150u,
    };
}

/** @brief The steps of a batch: the state set, the driver standing still, so
 *         no run is needed behind a picture. */
static void pose_step(const char *what)
{
    plane_batch_t *b = &pb.b;
    pb.on = false;
    feed_meter();
    result_at(rplane_at(PLANE_K_AILERON_L1), PLANE_PASSED, 199, -121, 0u);
    b->key = rplane_at(PLANE_K_AILERON_R1);
    b->all = false;
    memset(b->waits, 0, sizeof(b->waits));
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        b->centered[k] = true;
    }
    if (strcmp(what, "center") == 0) {
        (void)plane_set_result(plane_ctl_edit(), rplane_at(PLANE_K_AILERON_L1),
                               PLANE_OPEN, "");
        b->all = true;
        b->key = rplane_at(PLANE_K_AILERON_L1);
        b->step = (uint8_t)PLANE_STEP_CENTER;
        for (unsigned i = 0u; i < b->ports; ++i) {
            b->waits[b->at[i]] = true;
        }
        rows_ok(false);
    } else if (strcmp(what, "only") == 0) {
        pose_step("center");
        pb.only = true;
    } else if (strcmp(what, "left-out") == 0) {
        (void)plane_set_result(plane_ctl_edit(), rplane_at(PLANE_K_AILERON_L1),
                               PLANE_OPEN, "");
        (void)plane_set_result(plane_ctl_edit(), rplane_at(PLANE_K_AILERON_R1),
                               PLANE_SKIPPED, "");
        b->all = true;
        b->key = rplane_at(PLANE_K_AILERON_L1);
        b->step = (uint8_t)PLANE_STEP_CENTER;
        rows_ok(false);
        b->waits[b->key] = b->waits[b->at[2]] = b->waits[b->at[3]] = true;
        ports_row();
    } else if (strcmp(what, "centering") == 0) {
        b->all = true;
        b->step = (uint8_t)PLANE_STEP_CENTERING;
        pb.row_n = 4u;
        (void)plane_set_result(plane_ctl_edit(), rplane_at(PLANE_K_AILERON_L1),
                               PLANE_OPEN, "");
        for (unsigned i = 1u; i < b->ports; ++i) {
            b->waits[b->at[i]] = true;
        }
        (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "%s",
                       ui_servo_str(SERVO_STR_PH_CENTER));
    } else if (strcmp(what, "one") == 0 || strcmp(what, "one-off") == 0
               || strcmp(what, "one-free") == 0
               || strcmp(what, "all-free") == 0) {
        /* CENTER for one servo: plugged in, after a STOP, without a node. */
        if (strstr(what, "free") != NULL) {
            plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        }
        b->all = what[0] == 'a';
        b->node_off = strcmp(what, "one-off") == 0;
        b->step = (uint8_t)PLANE_STEP_CENTER;
        b->waits[b->key] = true;
        rows_ok(false);
        if (b->all) {
            card_bad();
            (void)snprintf(pb.row[1].value, sizeof(pb.row[1].value), "%s",
                           TR(PB_T_WRITING));
            (void)snprintf(pb.row[1].why, sizeof(pb.row[1].why), "%s",
                           TR(PB_WRITING));
        }
    } else if (strcmp(what, "look") == 0) {
        b->step = (uint8_t)PLANE_STEP_LOOK;
        pb.have = true;
        pb.res.code = SERVO_RUN_C_NOT_SEEN;
    } else if (strcmp(what, "away") == 0) {
        /* The node's row beside the widest value: bound, not linked. */
        b->all = false;
        b->key = rplane_at(PLANE_K_AILERON_R1);
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        srv_view_t v = *srvn_screen_view();
        v.link = (uint8_t)SRV_LINK_CONNECTING;
        v.fresh = false;
        srvn_screen_set_view(&v, 1000u);
        node_rows();
    } else if (strcmp(what, "wire") == 0) {
        b->all = true;
        b->waits[rplane_at(PLANE_K_AILERON_L1)] = true;
        b->waits[rplane_at(PLANE_K_ELEVATOR_1)] = true;
        plane_batch_rewire(b, 5u);
    } else if (strcmp(what, "center-narrow") == 0) {
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        b->all = true;
        b->key = rplane_at(PLANE_K_AILERON_R1);
        b->step = (uint8_t)PLANE_STEP_CENTER;
        rows_ok(false);
        b->waits[b->key] = b->waits[b->at[2]] = b->waits[b->at[3]] = true;
        ports_row();
        narrow_row();
    } else if (strcmp(what, "ready") == 0
               || strcmp(what, "ready-way") == 0
               || strcmp(what, "ready-narrow") == 0) {
        b->step = (uint8_t)PLANE_STEP_READY;
        if (strcmp(what, "ready-narrow") == 0) {
            plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        } else if (what[5] != '\0') {
            way_known(b->key, PLANE_THROW_DOWN);
        }
        rows_ok(true);
        if (strcmp(what, "ready-narrow") == 0) {
            narrow_row();
        }
    } else if (strncmp(what, "ready-test", 10u) == 0) {
        /* A TEST: its steps, 7.4V for every servo, and one set to 6.0V. */
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_TEST;
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        if (what[10] != '\0') {
            pb_check_t *r = &pb.row[3];
            r->bad = strcmp(what, "ready-test-low") == 0;
            r->warn = !r->bad;
            if (strcmp(what, "ready-test-on") == 0) {
                (void)snprintf(r->value, sizeof(r->value), TR(PB_T_ON_AT),
                               "5.0V", 7u, 4u);
                (void)snprintf(r->why, sizeof(r->why), TR(PB_ON_WHY), 7u, 4u,
                               5u, 0u);
                return;
            }
            if (strcmp(what, "ready-test-hv") == 0) {
                (void)snprintf(r->value, sizeof(r->value), "7.4V");
            }
            if (r->bad) {
                (void)snprintf(r->why, sizeof(r->why), TR(PB_HV_LOW_STEP),
                               "P4", 4u, 8u, 6u, 0u);
            } else {
                (void)snprintf(r->why, sizeof(r->why), TR(PB_HV_WHY), 7u, 4u,
                               "P1 P2 P3 P4");
            }
        }
    } else if (strcmp(what, "ready-free") == 0) {
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        pb.failed = (uint8_t)PLANE_ST_FULL;
        pb.row[1].bad = true;
        (void)snprintf(pb.row[1].value, sizeof(pb.row[1].value), "%s",
                       TR(PB_T_NOT_SAVED));
        (void)snprintf(pb.row[1].why, sizeof(pb.row[1].why), "%s",
                       pl_store_text(PLANE_ST_FULL));
    } else if (strcmp(what, "no-goals") == 0) {
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        pb.row[3].bad = true;
        (void)snprintf(pb.row[3].value, sizeof(pb.row[3].value), "%s",
                       TR(PB_T_NOT_SET));
        (void)snprintf(pb.row[3].why, sizeof(pb.row[3].why), "%s",
                       TR(PB_NO_GOALS));
    } else if (strcmp(what, "refused") == 0) {
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        card_bad();
        pb.rows = 6u;           /* the last one makes room for the reason */
        (void)snprintf(pb.row[1].value, sizeof(pb.row[1].value), "%s",
                       TR(PB_T_NO_CARD));
        (void)snprintf(pb.row[1].why, sizeof(pb.row[1].why), "%s",
                       TR(PB_LOST));
        pb.failed = (uint8_t)PLANE_ST_NO_CARD;
    } else if (strcmp(what, "maker") == 0) {
        b->key = rplane_at(PLANE_K_ELEVATOR_2);
        b->at[2] = b->key;
        result_at(rplane_at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_PASSED, 181, -179, 0u);
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "P3");
        /* As the screen leaves out what its buttons have no room for. */
        pb.rows = 4u;
        pb.row[3].bad = true;
        pb.row[3].label = TR(PB_L_MAKER);
        (void)snprintf(pb.row[3].value, sizeof(pb.row[3].value), "%s",
                       TR(PB_T_CHOOSE));
        (void)snprintf(pb.row[3].why, sizeof(pb.row[3].why), "%s",
                       TR(PB_MAKER_WHY));
    } else if (strcmp(what, "running") == 0 || strcmp(what, "way") == 0
               || strcmp(what, "way-rudder") == 0
               || strcmp(what, "other") == 0
               || strncmp(what, "near", 4) == 0) {
        b->step = (uint8_t)PLANE_STEP_RUNNING;
        (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "%s",
                       ui_servo_str(servo_rauto_phase_str(
                           SERVO_RAUTO_PH_SEARCH)));
        pb.st.step = 4u;
        pb.st.steps = 11u;
        pb.st.angle = true;
        pb.st.angle_deg = 7.4f;
        pb.ask = what[0] != 'r';
        if (what[0] == 'n') {
            end_asked(what);
        }
        pb.asked.kind = what[0] == 'w'   ? SERVO_ASK_MOVE
                        : what[0] == 'n' ? SERVO_ASK_END : SERVO_ASK_SERVO;
        pb.asked.left_ms = 24000u;
        pb.asked.diff = SERVO_DIFF_MODEL | SERVO_DIFF_RANGE
                        | SERVO_DIFF_ID;
        if (strcmp(what, "way-rudder") == 0) {
            b->key = rplane_at(PLANE_K_RUDDER_1);
            b->side = true;
        }
    } else if (strcmp(what, "pass") == 0 || strcmp(what, "fail") == 0
               || strcmp(what, "stop") == 0 || strcmp(what, "error") == 0
               || strcmp(what, "kept") == 0) {
        b->step = (uint8_t)PLANE_STEP_RESULT;
        const bool pass = what[0] == 'p', fail = what[0] == 'f';
        b->ended = (uint8_t)(pass            ? PLANE_ENDED_PASS
                             : fail          ? PLANE_ENDED_FAIL
                             : what[0] == 's' ? PLANE_ENDED_STOP
                             : what[0] == 'e' ? PLANE_ENDED_ERROR
                                              : PLANE_ENDED_MOVE);
        b->node_off = !pass;
        if (pass || what[0] == 'k') {
            way_known(b->key, PLANE_THROW_DOWN);
        }
        pb.move = what[0] == 'k' ? (uint8_t)PLANE_MOVE_DIRECTION : 0u;
        result_at(b->key, pass   ? PLANE_PASSED
                          : fail ? PLANE_FAILED : PLANE_OPEN, -119, 198,
                  pass            ? 0u
                  : fail          ? (uint16_t)SERVO_RUN_C_NO_EFFECT
                  : what[0] == 's' ? (uint16_t)SERVO_RUN_C_STOP
                  : what[0] == 'e' ? (uint16_t)SERVO_RUN_C_ANGLE_SILENT
                                   : (uint16_t)PLANE_WHY_MOVE_WAY);
        if (fail) {
            plane_ctl_batch()->row[b->key].idle_ma = 240u;
        }
        if (what[0] == 'k' || what[0] == 's') {
            plane_ctl_batch()->row[b->key].throws = false;
            plane_ctl_batch()->row[b->key].ends = false;
        }
    } else if (strcmp(what, "left") == 0) {
        b->step = (uint8_t)PLANE_STEP_RESULT;
        b->ended = (uint8_t)PLANE_ENDED_FAIL;
        b->node_off = true;
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        plane_ctl_batch()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        result_at(b->key, PLANE_FAILED, 0, 0,
                  (uint16_t)SERVO_RUN_C_END_NEAR);
        plane_ctl_batch()->row[b->key].throws = false;
        plane_ctl_batch()->row[b->key].left_pct[0] = 22u;
    } else if (strcmp(what, "pass-plugged") == 0
               || strcmp(what, "pass-last") == 0) {
        /* A servo plugged in for the batch: its dot has the port. */
        const bool last = what[5] == 'l';
        b->step = (uint8_t)PLANE_STEP_RESULT;
        b->ended = (uint8_t)PLANE_ENDED_PASS;
        b->key = last ? rplane_at(PLANE_K_RUDDER_1) : rplane_at(PLANE_K_ELEVATOR_2);
        b->at[2] = rplane_at(PLANE_K_ELEVATOR_2);
        result_at(rplane_at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_PASSED, 181, -179, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 178, -182, 0u);
        if (last) {
            result_at(rplane_at(PLANE_K_RUDDER_1), PLANE_PASSED, 251, -248, 0u);
            way_known(rplane_at(PLANE_K_RUDDER_1), PLANE_THROW_UP);
        }
    } else if (strncmp(what, "search-", 7) == 0) {
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        plane_ctl_batch()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        plane_ctl_batch()->writes = false;
        const bool end = strcmp(what, "search-end") == 0;
        const bool binds = strcmp(what, "search-binds") == 0;
        b->step = (uint8_t)(end ? PLANE_STEP_END : PLANE_STEP_RESULT);
        b->ended = (uint8_t)(binds ? PLANE_ENDED_BINDS : PLANE_ENDED_FREE);
        result_at(rplane_at(PLANE_K_AILERON_L1), PLANE_FREE, 0, 0, 0u);
        plane_ctl_batch()->row[rplane_at(PLANE_K_AILERON_L1)].throws = false;
        result_at(b->key, (binds || end) ? PLANE_BINDS : PLANE_FREE, 0, 0,
                  0u);
        plane_row_t *r = &plane_ctl_batch()->row[b->key];
        r->throws = false;
        if (binds || end) {
            r->bound = 4u;
            r->bind_us[0] = 1120u;
            r->bind_us[1] = 1890u;
        }
        if (end) {
            result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_FREE, 0, 0, 0u);
            result_at(rplane_at(PLANE_K_ELEVATOR_2), PLANE_BINDS, 0, 0, 0u);
            plane_ctl_batch()->row[rplane_at(PLANE_K_ELEVATOR_2)].bound = 2u;
            plane_ctl_batch()->row[rplane_at(PLANE_K_ELEVATOR_2)].bind_us[0] = 1085u;
            result_at(rplane_at(PLANE_K_RUDDER_1), PLANE_FAILED, 0, 0,
                      (uint16_t)SERVO_RUN_C_NOT_AT_REST);
            result_at(rplane_at(PLANE_K_OTHER_1), PLANE_SKIPPED, 0, 0, 0u);
            b->key = PLANE_K_NONE;
        }
    } else if (strcmp(what, "plug") == 0) {
        b->key = rplane_at(PLANE_K_ELEVATOR_2);
        b->step = (uint8_t)PLANE_STEP_PLUG;
        pb.plug = 1u;
        b->at[2] = rplane_at(PLANE_K_ELEVATOR_1);
        result_at(rplane_at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0, 0u);
    } else if (strcmp(what, "upright") == 0) {
        b->side = true;
        b->step = (uint8_t)PLANE_STEP_SIDE;
    } else if (strcmp(what, "end-open") == 0) {
        /* A position whose servo is gone, one still open. */
        (void)plane_set_servo(plane_ctl_edit(), rplane_at(PLANE_K_ELEVATOR_2), "", NULL);
        b->step = (uint8_t)PLANE_STEP_END;
        b->key = PLANE_K_NONE;
    } else if (strcmp(what, "side") == 0) {
        b->key = rplane_at(PLANE_K_RUDDER_1);
        b->at[0] = rplane_at(PLANE_K_ELEVATOR_2);
        b->step = (uint8_t)PLANE_STEP_SIDE;
        result_at(rplane_at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 181, -179, 0u);
    } else if (strcmp(what, "end") == 0) {
        b->step = (uint8_t)PLANE_STEP_END;
        if (plane_ctl_plane()->pos[rplane_at(PLANE_K_ELEVATOR_2)].port
            == PLANE_PORT_NONE) {
            b->at[0] = rplane_at(PLANE_K_ELEVATOR_2);
        }
        b->key = PLANE_K_NONE;
        result_at(rplane_at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(rplane_at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0,
                  (uint16_t)SERVO_RUN_C_NO_EFFECT);
        result_at(rplane_at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 181, -179, 0u);
        result_at(rplane_at(PLANE_K_RUDDER_1), PLANE_PASSED, 251, -248, 0u);
    }
    pb.run = plane_ctl_plane()->run;
    if (strcmp(what, "unsaved") == 0) {
        pb.failed = (uint8_t)PLANE_ST_NO_CARD;
        pl_pop_open(PLANE_POP_UNSAVED);
    }
    /* The comparison waits in the programmer's session, the bench SAFE. */
    ui_bench_status_t st = *ui_router_status();
    st.armed = pb_driven() && strcmp(what, "other") != 0
               && strncmp(what, "near", 4) != 0;
    if (pb_on_node()) {
        st.node = st.armed ? UI_NODE_ARMED : UI_NODE_NONE;
        st.armed = false;       /* the node drives, the bench stays SAFE */
        if (b->step == (uint8_t)PLANE_STEP_CENTER
            || b->step == (uint8_t)PLANE_STEP_READY) {
            node_rows();
        }
    }
    st.armed_roles = st.armed ? UI_ARMED_SERVO : 0u;
    ui_router_set_status(&st);
}

/** @brief A batch at its end with one result for every servo. */
static void pose_all(plane_state_t st)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    pose_step("end");
    for (size_t i = 0u; i < n; ++i) {
        if (p->pos[keys[i]].servo[0] != '\0'
            && plane_batch_takes(p, keys[i], (plane_run_t)p->run)) {
            plane_pos_info_t info;
            (void)plane_pos_info(p, keys[i], &info);
            result_at(keys[i], st, info.side == PLANE_SIDE_RIGHT ? -198 : 201,
                      info.side == PLANE_SIDE_RIGHT ? 119 : -121, 0u);
            plane_ctl_batch()->row[keys[i]].throws = st == PLANE_PASSED;
        }
    }
}

/** @brief The batch is LIMIT RUN, SEARCH ONLY. */
static void set_limit(void)
{
    plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
    plane_ctl_batch()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
    plane_ctl_batch()->writes = false;
}

/** @brief LIMIT RUN's own line of a run, and no angle. */
static void limit_phase(void)
{
    pb.st.angle = false;
    pb.ask = false;
    (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "%s",
                   ui_servo_str(servo_limrun_phase_str(
                       SERVO_LIMRUN_PH_SEARCH)));
}

/** @brief LIMIT RUN, SEARCH ONLY: a step of it.
 *  @param what The step; "end" for every servo FREE. */
static void pose_limit(const char *what)
{
    set_limit();
    if (strcmp(what, "end") == 0) {
        pose_all(PLANE_FREE);
        return;
    }
    pose_step(what);
    result_at(rplane_at(PLANE_K_AILERON_L1),
              pb.b.all ? PLANE_OPEN : PLANE_FREE, 0, 0, 0u);
    plane_ctl_batch()->row[rplane_at(PLANE_K_AILERON_L1)].throws = false;
    if (strcmp(what, "running") == 0) {
        limit_phase();
    }
}

/** @brief Each port has the servo the plane gives it; one without a port is
 *         plugged in at port 1. */
static void ports_as_drawn(plane_key_t key, bool plugged)
{
    const plane_t *p = plane_ctl_plane();
    for (unsigned i = 0u; i < pb.b.ports; ++i) {
        pb.b.at[i] = PLANE_K_NONE;
    }
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        const unsigned port = p->pos[k].servo[0] != '\0' ? p->pos[k].port : 0u;
        if (port != PLANE_PORT_NONE && port <= pb.b.ports) {
            pb.b.at[port - 1u] = (plane_key_t)k;
        }
    }
    if (plugged && key < PLANE_KEYS && p->pos[key].port == PLANE_PORT_NONE) {
        pb.b.at[0] = key;
    }
}

/** @brief One servo of the batch with the others all in one state: the first
 *         one, before any other, or one without a port, which a fin's page
 *         SIDE and its plug, at port 1, stand before.
 *  @param what plug, side, center, ready, running, way, pass (FREE in LIMIT
 *         RUN), or end
 *  @param key the servo  @param others the state of every other one */
static void pose_one(const char *what, plane_key_t key, plane_state_t others)
{
    const plane_t *p = plane_ctl_plane();
    const bool limit = p->run == (uint8_t)PLANE_RUN_LIMIT_RUN;
    const bool plug = strcmp(what, "plug") == 0;
    const bool side = strcmp(what, "side") == 0;
    const bool center = strcmp(what, "center") == 0;
    const bool pass = strcmp(what, "pass") == 0, end = strcmp(what, "end") == 0;
    const bool fin = plane_group(key) == PLANE_G_RUDDERS;
    pose_step(plug || side   ? "plug"
              : center       ? "one"
              : pass || end  ? "pass"
              : fin && strcmp(what, "way") == 0 ? "way-rudder" : what);
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        if (p->pos[keys[i]].servo[0] != '\0') {
            result_at(keys[i], keys[i] == key ? PLANE_OPEN : others, 201, -121,
                      0u);
            if (others != PLANE_FREE) {
                plane_ctl_batch()->row[keys[i]].ends = others == PLANE_PASSED;
            }
        }
    }
    pb.b.key = key;
    pb.b.side = fin && !limit && !side;
    ports_as_drawn(key, !plug && !side);
    if (side) {
        pb.b.step = (uint8_t)PLANE_STEP_SIDE;
    } else if (center || strcmp(what, "ready") == 0) {
        memset(pb.b.waits, 0, sizeof(pb.b.waits));
        pb.b.waits[key] = true;
        rows_ok(!center);
        node_rows();
    } else if (limit && strcmp(what, "running") == 0) {
        limit_phase();
    } else if (pass || end) {
        if (limit) {
            pb.b.ended = (uint8_t)PLANE_ENDED_FREE;
            result_at(key, PLANE_FREE, 0, 0, 0u);
        } else {
            way_known(key, PLANE_THROW_UP);
            result_at(key, PLANE_PASSED, 251, -248, 0u);
        }
        if (end) {
            pb.b.step = (uint8_t)PLANE_STEP_END;
            pb.b.key = PLANE_K_NONE;
        }
    }
}

/** @brief A view of one servo: "first-" the first, "last-" the last one, run
 *         alone, "fifth-" the last one after the others passed.
 *  @param what The view behind "batch-" or "limit-"
 *  @return false for another view */
bool rplane_pose_single(const char *what)
{
    const bool limit = plane_ctl_plane()->run == (uint8_t)PLANE_RUN_LIMIT_RUN;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_batch_order(plane_ctl_plane(),
                                       (plane_run_t)plane_ctl_plane()->run,
                                       pb.b.ports, keys);
    if (n == 0u) {
        return false;
    }
    if (strncmp(what, "first-", 6) == 0) {
        pose_one(what + 6, keys[0], PLANE_OPEN);
    } else if (strncmp(what, "last-", 5) == 0) {
        pose_one(what + 5, keys[n - 1u], PLANE_SKIPPED);
    } else if (strncmp(what, "fifth-", 6) == 0) {
        pose_one(what + 6, keys[n - 1u], limit ? PLANE_FREE : PLANE_PASSED);
    } else {
        return false;
    }
    return true;
}

/** @brief How the node sits: a run its first move ended, a hinge too steep
 *         before GO, a V tail.
 *  @param what askew, small, steep, held, ready-steep or ready-vtail
 *  @return false for another step */
static bool pose_sits(const char *what)
{
    const uint16_t code = strcmp(what, "askew") == 0
                              ? (uint16_t)PLANE_WHY_NODE_ASKEW
                          : strcmp(what, "small") == 0
                              ? (uint16_t)PLANE_WHY_MOVE_SMALL
                          : strcmp(what, "steep") == 0
                              ? (uint16_t)PLANE_WHY_HINGE_STEEP : 0u;
    if (code != 0u) {
        pose_step("stop");
        pb.b.ended = (uint8_t)PLANE_ENDED_MOVE;
        plane_ctl_batch()->row[pb.b.key].code = code;
        return true;
    }
    if (strcmp(what, "held") == 0) {    /* an error after a write */
        pose_step("stop");
        pb.b.ended = (uint8_t)PLANE_ENDED_ERROR;
        plane_ctl_batch()->row[pb.b.key].code = SERVO_RUN_C_ANGLE_LOST;
        pb.have = true;
        pb.res.held = (servo_run_held_t){ .on = true, .was = { 120u, 120u },
                                          .now = { 96u, 104u } };
        return true;
    }
    if (strcmp(what, "ready-steep") == 0) {
        pose_step("ready");
        pb_check_t *r = &pb.row[pb.rows - 1u];
        r->bad = true;
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_STEEP));
        (void)snprintf(r->why, sizeof(r->why), "%s", TR(PB_LAY_LEVEL));
        return true;
    }
    if (strcmp(what, "ready-vtail") == 0) {
        plane_t *p = plane_ctl_edit();
        (void)plane_set_count(p, PLANE_ASK_TAIL, PLANE_TAIL_V);
        rplane_fit(p, PLANE_K_VTAIL_L, "KST_X08-00010", 3u);
        rplane_goal(p, PLANE_G_VTAIL, 180u, 180u, 50u);
        pose_step("ready");
        pb.b.key = PLANE_K_VTAIL_L;
        pb.b.at[2] = PLANE_K_VTAIL_L;
        plane_ctl_batch()->row[PLANE_K_VTAIL_L].maker =
            (uint8_t)PLANE_MAKER_KST;
        rows_ok(true);
        return true;
    }
    return false;
}

/** @brief The glider of a batch on a servo node: 9 servos on S1 to S9, one
 *         without a port. */
const char *rplane_node_plane(void)
{
    static plane_t p;
    static const plane_key_t k_at[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_FLAP_L1,
        PLANE_K_FLAP_R1, PLANE_K_ELEVATOR_1, PLANE_K_RUDDER_1,
        PLANE_K_AIRBRAKE_L, PLANE_K_AIRBRAKE_R, PLANE_K_OTHER_1,
        PLANE_K_OTHER_2,
    };
    const char *name = rplane_file(&p);
    if (name != NULL) {
        rplane_card_plane(name, &p);
        return name;
    }
    (void)plane_init(&p, PLANE_GLIDER);
    (void)plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u);
    (void)plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_CROSS);
    (void)plane_set_count(&p, PLANE_ASK_OTHERS, 2u);
    (void)plane_set_node(&p, NODE_ADDR, NODE_NAME);
    for (unsigned i = 0u; i < sizeof(k_at) / sizeof(k_at[0]); ++i) {
        char id[24];
        (void)snprintf(id, sizeof(id), "KST_X10-0010%u", i);
        rplane_fit(&p, k_at[i], id, i < 9u ? i + 1u : PLANE_PORT_NONE);
        (void)snprintf(id, sizeof(id), "Servos/KST_X10-0010%u", i);
        rplane_card_dir(id);
    }
    rplane_goal(&p, PLANE_G_AILERONS, 200u, 120u, 45u);
    rplane_card_plane("ASW 28", &p);
    return "ASW 28";
}

/** @brief The node as its frames show it: linked, bonded, everything off.
 *  @param accepted The link is.  @param no_hold The node takes a run by the
 *         panel's hold alone; else its own is asked too. */
static void node_view(bool accepted, bool no_hold)
{
    srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = v.win_fresh = true;
    v.bond = (uint8_t)SRVB_BONDED;
    v.f.board = OUTBIND_BOARD_RSN9;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.flags = (uint16_t)(RCNODE_SF_IOMCU
                           | (accepted ? RCNODE_SF_ACCEPTED : 0u)
                           | (no_hold ? RCNODE_SF_RUN_FREE : 0u));
    v.f.fitted = 0x01FFu;
    v.win_st = SRV_WINS_ON;
    srvn_screen_set_view(&v, 1000u);
}

/** @brief A view of a batch on a servo node.
 *  @param what The view behind "node-".  @param name The plane. */
static void pose_node(const char *what, const char *name)
{
    node_view(strcmp(what, "accept") != 0, strcmp(what, "center") == 0
                                                 || strncmp(what, "fine-", 5) == 0);
    if (strcmp(what, "runs-other") == 0) {
        settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
        settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A11");
    }
    rplane_open(name);
    rplane_tap(PLANE_C_BATCH, 0);
    if (strncmp(what, "runs", 4) == 0) {
        return;
    }
    rplane_tap(PLANE_C_START, 0);
    rplane_frames(6);
    if (strncmp(what, "fine-", 5) == 0) {
        rplane_pose_fine(what + 5);
        return;
    }
    plane_batch_t *b = &pb.b;
    pb.on = strcmp(what, "accept") == 0;
    if (strcmp(what, "center") == 0) {
        rows_ok(false);
        if (!s_map.on) {
            (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "S1-S9");
        }
        (void)pb_node_rows(true);
    } else if (strcmp(what, "note") == 0 || strcmp(what, "owed") == 0) {
        /* What a port had is not known, or waits at another node. */
        uint8_t note[SNP_NOTE_MAX] = { 1u };
        snp_note_t o = { .k = 4u };
        (void)snprintf(o.addr, sizeof(o.addr), "A0:B1:C2:7F:3A:22 P");
        servo_run_node_store(NULL, NULL, note,
                             what[0] == 'n' ? 1u : snp_note_put(&o, note));
        rows_ok(false);
        (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "S1-S9");
        row_ok("RUN", TR(PB_T_REFUSED_N));
        pb.row[3].bad = true;
        (void)snprintf(pb.row[3].why, sizeof(pb.row[3].why), "%s",
                       servo_run_node_owed());
    } else if (strcmp(what, "ready") == 0) {
        b->all = false;
        b->key = rplane_at(PLANE_K_AILERON_R1);
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        node_rows();
    } else if (strcmp(what, "away") == 0) {
        /* The node's row beside the widest value: bound, not linked. */
        b->all = false;
        b->key = rplane_at(PLANE_K_AILERON_R1);
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        srv_view_t v = *srvn_screen_view();
        v.link = (uint8_t)SRV_LINK_CONNECTING;
        v.fresh = false;
        srvn_screen_set_view(&v, 1000u);
        node_rows();
    } else if (strcmp(what, "wire") == 0) {
        plane_batch_rewire(b, 0x01FFu);
    } else if (strcmp(what, "plug") == 0) {
        b->all = false;
        b->key = PLANE_K_OTHER_2;
        b->step = (uint8_t)PLANE_STEP_PLUG;
        pb.plug = 7u;
    } else if (strcmp(what, "unseen") == 0) {
        b->all = false;
        b->key = rplane_at(PLANE_K_AILERON_R1);
        b->step = (uint8_t)PLANE_STEP_RESULT;
        b->ended = (uint8_t)PLANE_ENDED_ERROR;
        pb.have = true;
        pb.res.off = SERVO_RUN_OFF_LOST;
        b->node_off = true;
        result_at(b->key, PLANE_OPEN, 0, 0, SERVO_RUN_C_NODE_LOST);
        plane_ctl_batch()->row[b->key].throws = false;
        plane_ctl_batch()->row[b->key].ends = false;
    }
}

/** @brief A view of a batch: its RUNS page by taps, a step posed.
 *  @param what The view behind "batch-".  @param name The plane, on the
 *         card. */
void rplane_pose_batch(const char *what, const char *name)
{
    if (strncmp(what, "node-", 5) == 0) {
        pose_node(what + 5, name);
        return;
    }
    if (strcmp(what, "runs-carrier") == 0) {
        ui_board_set(OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    }
    rplane_open(name);
    if (plane_ctl_plane()->target == (uint8_t)PLANE_ON_NODE) {
        node_view(true, true);
    }
    if (strcmp(what, "plane") == 0) {
        return;
    }
    rplane_tap(PLANE_C_BATCH, 0);
    if (strncmp(what, "runs", 4) == 0) {
        pb.starting = strcmp(what, "runs-writing") == 0;
        if (strcmp(what, "runs-narrow") == 0) {
            rplane_tap(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
            rplane_tap(PLANE_C_PULSES, (int)PLANE_PULSES_NARROW);
        }
        if (strcmp(what, "runs-lost") == 0) {
            pb.pulses = (uint8_t)PLANE_PULSES_COUNT;
        }
        if (strcmp(what, "runs-limit") == 0) {
            rplane_tap(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
        }
        return;
    }
    rplane_tap(PLANE_C_START, 0);
    rplane_frames(6);
    if (strncmp(what, "again", 5) == 0) {
        pb.on = false;
        result_at(rplane_at(PLANE_K_AILERON_L1), PLANE_PASSED, 199, -121, 0u);
        plane_ctl_edited();
        plane_ctl_ask_save(false);
        rplane_frames(4);
        pl_go(PLANE_PAGE_PLANE);
        if (strcmp(what, "again-bad") == 0) {
            char path[PLANE_BATCH_PATH_SIZE];
            (void)plane_batch_path(path, sizeof(path), name, 1u);
            rplane_card_put(path, "rcbench batch, format 1\n", 24u);
        }
        rplane_tap(PLANE_C_BATCH, 0);
        rplane_frames(4);
        return;
    }
    if (pose_sits(what)) {
        return;
    }
    if (strncmp(what, "fine-", 5) == 0) {
        rplane_pose_fine(what + 5);
        return;
    }
    if (strcmp(what, "wire-one") == 0) {
        pose_step("wire");
        result_at(rplane_at(PLANE_K_AILERON_L1), PLANE_OPEN, 0, 0, 0u);
        ports_as_drawn(PLANE_K_NONE, false);
        plane_batch_rewire(&pb.b, 1u);
        return;
    }
    if (strncmp(what, "limit-", 6) == 0) {
        set_limit();
        if (!rplane_pose_single(what + 6)) {
            pose_limit(what + 6);
        }
    } else if (rplane_pose_single(what)) {
        return;
    } else if (strcmp(what, "end-pass") == 0) {
        pose_all(PLANE_PASSED);
    } else {
        pose_step(what);
    }
}

