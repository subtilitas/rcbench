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
 * The batch's views take another plane from the file that the environment
 * variable RCBENCH_PLANE_FILE names, a plane.csv in a folder of its name:
 *
 *     RCBENCH_PLANE_FILE="$PWD/Planes/My plane/plane.csv" \
 *         python3 tools/render_ui.py -o out.png plane-batch-ready
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plane_card_rig.h"
#include "plane_file.h"
#include "plane_screen.h"
#include "settings.h"
#include "touch_types.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"

/* Last: PLANE's own state, posed for the steps of a batch. */
#include "../../shared/ui/plane/plane_batch_int.h"
#include "outputs.h"
#include "prog_choice.h"
#include "servo_rudder_auto.h"
#include "servo_node_prep.h"
#include "servo_run.h"
#include "servo_screen.h"
#include "srv_bond.h"
#include "srvn_screen.h"
#include "ui_board.h"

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

/* --------------------------------------------------------------- a batch */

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
static plane_key_t at(plane_key_t key)
{
    for (size_t i = 0u; s_map.on && i < 6u; ++i) {
        if (k_posed[i] == key) {
            return s_map.to[i];
        }
    }
    return key;
}

/** @brief The plane of the file RCBENCH_PLANE_FILE names, a plane.csv; its
 *         folder is its name.  Its servos in the order of their ports, then
 *         those without one, stand for the poses' positions.
 *  @return the name; NULL without a file, or for one that does not read */
static const char *file_plane(plane_t *p)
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
    for (unsigned port = 1u; port <= PLANE_NODE_PORTS + 1u; ++port) {
        const unsigned want = port <= PLANE_NODE_PORTS ? port
                                                       : PLANE_PORT_NONE;
        for (size_t i = 0u; i < have && to < 6u; ++i) {
            const plane_pos_t *pos = plane_pos(p, keys[i]);
            if (pos->servo[0] != '\0' && pos->port == want) {
                char dir[48];
                (void)snprintf(dir, sizeof(dir), "Servos/%s", pos->servo);
                pcard_dir(dir);
                s_map.to[to++] = keys[i];
            }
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
static const char *batch_plane(void)
{
    static plane_t p;
    const char *name = file_plane(&p);
    if (name != NULL) {
        pcard_plane(name, &p);
        return name;
    }
    (void)plane_init(&p, PLANE_MOTOR);
    (void)plane_set_count(&p, PLANE_ASK_FLAPS, 0u);
    (void)plane_set_count(&p, PLANE_ASK_ELEVATORS, 2u);
    (void)plane_set_count(&p, PLANE_ASK_OTHERS, 1u);
    (void)plane_set_name(&p, PLANE_K_OTHER_1, "tow hook");
    fit(&p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
    fit(&p, PLANE_K_AILERON_R1, "KST_X10-0000B", 2u);
    fit(&p, PLANE_K_ELEVATOR_1, "KST_X08-0000E", 3u);
    fit(&p, PLANE_K_ELEVATOR_2, "BLUE_B5-00031", PLANE_PORT_NONE);
    fit(&p, PLANE_K_RUDDER_1, "HITEC_D485-00011", 4u);
    fit(&p, PLANE_K_OTHER_1, "KST_X08-0000F", PLANE_PORT_NONE);
    goal(&p, PLANE_G_AILERONS, 200u, 120u, 45u);
    goal(&p, PLANE_G_ELEVATORS, 180u, 180u, 50u);
    goal(&p, PLANE_G_RUDDERS, 250u, 250u, 80u);
    pcard_plane("Bixler", &p);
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
    row_ok(TR(PB_L_CARD), TR(SET_SAVED));
    row_ok(TR(PB_L_PULSE), "1000/1500/2000us");
    if (ready && plane_ctl_plane()->run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        const plane_learned_t *l = pb_way_now();
        char way[32], buf[16];
        (void)snprintf(way, sizeof(way), "1000us: %s",
                       pb_label(PLANE_C_WAY, l->at_1000us, buf, sizeof(buf)));
        row_ok(TR(PL_ANGLES_ONE), "20.0° / 12.0°");
        row_ok(TR(PB_L_WAY), l->known ? way : TR(PB_WAY_ASKS));
        row_ok(TR(RDY_ANGLE), "0.3°");
    }
}

/** @brief Results of positions behind the one shown. */
static void result_at(plane_key_t key, plane_state_t st, int t0, int t1,
                      uint16_t code)
{
    if (key >= PLANE_KEYS) {
        return;                 /* the plane of a file has fewer servos */
    }
    plane_row_t *r = &plane_ctl_batch()->row[key];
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
    plane_ctl_batch()->pulses = (uint8_t)PLANE_PULSES_NARROW;
    pb.row[2].warn = true;
    (void)pb_pulse_text((uint8_t)PLANE_PULSES_NARROW, pb.row[2].value,
                        sizeof(pb.row[2].value));
    (void)snprintf(pb.row[2].why, sizeof(pb.row[2].why), TR(PB_PULSE_WHY),
                   TR(PB_PU_NARROW));
}

/** @brief The steps of a batch: the state set, the driver standing still, so
 *         no run is needed behind a picture. */
static void pose_step(const char *what)
{
    plane_batch_t *b = &pb.b;
    pb.on = false;
    feed_meter();
    result_at(at(PLANE_K_AILERON_L1), PLANE_PASSED, 199, -121, 0u);
    b->key = at(PLANE_K_AILERON_R1);
    b->all = false;
    memset(b->waits, 0, sizeof(b->waits));
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        b->centered[k] = true;
    }
    if (strcmp(what, "center") == 0) {
        (void)plane_set_result(plane_ctl_edit(), at(PLANE_K_AILERON_L1),
                               PLANE_OPEN, "");
        b->all = true;
        b->key = at(PLANE_K_AILERON_L1);
        b->step = (uint8_t)PLANE_STEP_CENTER;
        for (unsigned i = 0u; i < b->ports; ++i) {
            b->waits[b->at[i]] = true;
        }
        rows_ok(false);
    } else if (strcmp(what, "only") == 0) {
        pose_step("center");
        pb.only = true;
    } else if (strcmp(what, "left-out") == 0) {
        (void)plane_set_result(plane_ctl_edit(), at(PLANE_K_AILERON_L1),
                               PLANE_OPEN, "");
        (void)plane_set_result(plane_ctl_edit(), at(PLANE_K_AILERON_R1),
                               PLANE_SKIPPED, "");
        b->all = true;
        b->key = at(PLANE_K_AILERON_L1);
        b->step = (uint8_t)PLANE_STEP_CENTER;
        rows_ok(false);
        b->waits[b->key] = b->waits[b->at[2]] = b->waits[b->at[3]] = true;
        ports_row();
    } else if (strcmp(what, "centering") == 0) {
        b->all = true;
        b->step = (uint8_t)PLANE_STEP_CENTERING;
        pb.row_n = 4u;
        (void)plane_set_result(plane_ctl_edit(), at(PLANE_K_AILERON_L1),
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
            pb.row[1].bad = true;
            (void)snprintf(pb.row[1].value, sizeof(pb.row[1].value), "%s",
                           TR(PB_T_WRITING));
            (void)snprintf(pb.row[1].why, sizeof(pb.row[1].why), "%s",
                           TR(PB_WRITING));
        }
    } else if (strcmp(what, "look") == 0) {
        b->step = (uint8_t)PLANE_STEP_LOOK;
        pb.have = true;
        pb.res.code = SERVO_RUN_C_NOT_SEEN;
    } else if (strcmp(what, "wire") == 0) {
        b->all = true;
        b->waits[at(PLANE_K_AILERON_L1)] = true;
        b->waits[at(PLANE_K_ELEVATOR_1)] = true;
        plane_batch_rewire(b, 5u);
    } else if (strcmp(what, "center-narrow") == 0) {
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        b->all = true;
        b->key = at(PLANE_K_AILERON_R1);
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
        pb.row[1].bad = true;
        (void)snprintf(pb.row[1].value, sizeof(pb.row[1].value), "%s",
                       TR(PB_T_NO_CARD));
        (void)snprintf(pb.row[1].why, sizeof(pb.row[1].why), "%s",
                       TR(PB_LOST));
        pb.failed = (uint8_t)PLANE_ST_NO_CARD;
    } else if (strcmp(what, "maker") == 0) {
        b->key = at(PLANE_K_ELEVATOR_2);
        b->at[2] = b->key;
        result_at(at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(at(PLANE_K_ELEVATOR_1), PLANE_PASSED, 181, -179, 0u);
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "P3");
        (void)snprintf(pb.row[3].value, sizeof(pb.row[3].value),
                       "18.0° / 18.0°");
        /* As the screen leaves out what its buttons have no room for. */
        pb.row[1] = pb.row[2];
        pb.row[2] = pb.row[3];
        pb.row[3] = pb.row[0];
        pb.rows = 4u;
        pb.row[3].bad = true;
        pb.row[3].label = TR(PB_L_MAKER);
        (void)snprintf(pb.row[3].value, sizeof(pb.row[3].value), "%s",
                       TR(PB_T_CHOOSE));
        (void)snprintf(pb.row[3].why, sizeof(pb.row[3].why), "%s",
                       TR(PB_MAKER_WHY));
    } else if (strcmp(what, "running") == 0 || strcmp(what, "way") == 0
               || strcmp(what, "way-rudder") == 0
               || strcmp(what, "other") == 0) {
        b->step = (uint8_t)PLANE_STEP_RUNNING;
        (void)snprintf(pb.st.phase, sizeof(pb.st.phase), "%s",
                       ui_servo_str(servo_rauto_phase_str(
                           SERVO_RAUTO_PH_SEARCH)));
        pb.st.step = 4u;
        pb.st.steps = 11u;
        pb.st.angle = true;
        pb.st.angle_deg = 7.4f;
        pb.ask = what[0] == 'w' || what[0] == 'o';
        pb.asked.kind = what[0] == 'w' ? SERVO_ASK_MOVE : SERVO_ASK_SERVO;
        pb.asked.left_ms = 24000u;
        pb.asked.diff = SERVO_DIFF_MODEL | SERVO_DIFF_RANGE
                        | SERVO_DIFF_ID;
        if (strcmp(what, "way-rudder") == 0) {
            b->key = at(PLANE_K_RUDDER_1);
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
    } else if (strcmp(what, "pass-plugged") == 0
               || strcmp(what, "pass-last") == 0) {
        /* A servo plugged in for the batch: its dot has the port. */
        const bool last = what[5] == 'l';
        b->step = (uint8_t)PLANE_STEP_RESULT;
        b->ended = (uint8_t)PLANE_ENDED_PASS;
        b->key = last ? at(PLANE_K_RUDDER_1) : at(PLANE_K_ELEVATOR_2);
        b->at[2] = at(PLANE_K_ELEVATOR_2);
        result_at(at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(at(PLANE_K_ELEVATOR_1), PLANE_PASSED, 181, -179, 0u);
        result_at(at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 178, -182, 0u);
        if (last) {
            result_at(at(PLANE_K_RUDDER_1), PLANE_PASSED, 251, -248, 0u);
            way_known(at(PLANE_K_RUDDER_1), PLANE_THROW_UP);
        }
    } else if (strncmp(what, "search-", 7) == 0) {
        plane_ctl_edit()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        plane_ctl_batch()->run = (uint8_t)PLANE_RUN_LIMIT_RUN;
        plane_ctl_batch()->writes = false;
        const bool end = strcmp(what, "search-end") == 0;
        const bool binds = strcmp(what, "search-binds") == 0;
        b->step = (uint8_t)(end ? PLANE_STEP_END : PLANE_STEP_RESULT);
        b->ended = (uint8_t)(binds ? PLANE_ENDED_BINDS : PLANE_ENDED_FREE);
        result_at(at(PLANE_K_AILERON_L1), PLANE_FREE, 0, 0, 0u);
        plane_ctl_batch()->row[at(PLANE_K_AILERON_L1)].throws = false;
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
            result_at(at(PLANE_K_ELEVATOR_1), PLANE_FREE, 0, 0, 0u);
            result_at(at(PLANE_K_ELEVATOR_2), PLANE_BINDS, 0, 0, 0u);
            plane_ctl_batch()->row[at(PLANE_K_ELEVATOR_2)].bound = 2u;
            plane_ctl_batch()->row[at(PLANE_K_ELEVATOR_2)].bind_us[0] = 1085u;
            result_at(at(PLANE_K_RUDDER_1), PLANE_FAILED, 0, 0,
                      (uint16_t)SERVO_RUN_C_NOT_AT_REST);
            result_at(at(PLANE_K_OTHER_1), PLANE_SKIPPED, 0, 0, 0u);
            b->key = PLANE_K_NONE;
        }
    } else if (strcmp(what, "plug") == 0) {
        b->key = at(PLANE_K_ELEVATOR_2);
        b->step = (uint8_t)PLANE_STEP_PLUG;
        pb.plug = 1u;
        b->at[2] = at(PLANE_K_ELEVATOR_1);
        result_at(at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0, 0u);
    } else if (strcmp(what, "upright") == 0) {
        b->side = true;
        b->step = (uint8_t)PLANE_STEP_SIDE;
    } else if (strcmp(what, "end-open") == 0) {
        /* A position whose servo is gone, one still open. */
        (void)plane_set_servo(plane_ctl_edit(), at(PLANE_K_ELEVATOR_2), "", NULL);
        b->step = (uint8_t)PLANE_STEP_END;
        b->key = PLANE_K_NONE;
    } else if (strcmp(what, "side") == 0) {
        b->key = at(PLANE_K_RUDDER_1);
        b->at[0] = at(PLANE_K_ELEVATOR_2);
        b->step = (uint8_t)PLANE_STEP_SIDE;
        result_at(at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0, 0u);
        result_at(at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 181, -179, 0u);
    } else if (strcmp(what, "end") == 0) {
        b->step = (uint8_t)PLANE_STEP_END;
        b->at[0] = at(PLANE_K_ELEVATOR_2);
        b->key = PLANE_K_NONE;
        result_at(at(PLANE_K_AILERON_R1), PLANE_PASSED, -119, 198, 0u);
        result_at(at(PLANE_K_ELEVATOR_1), PLANE_FAILED, 0, 0,
                  (uint16_t)SERVO_RUN_C_NO_EFFECT);
        result_at(at(PLANE_K_ELEVATOR_2), PLANE_PASSED, 181, -179, 0u);
        result_at(at(PLANE_K_RUDDER_1), PLANE_PASSED, 251, -248, 0u);
    }
    pb.run = plane_ctl_plane()->run;
    if (strcmp(what, "unsaved") == 0) {
        pb.failed = (uint8_t)PLANE_ST_NO_CARD;
        pl_pop_open(PLANE_POP_UNSAVED);
    }
    /* The comparison waits in the programmer's session, the bench SAFE. */
    ui_bench_status_t st = *ui_router_status();
    st.armed = pb_driven() && strcmp(what, "other") != 0;
    st.armed_roles = st.armed ? UI_ARMED_SERVO : 0u;
    ui_router_set_status(&st);
}

/** @brief The glider of a batch on a servo node: 9 servos on S1 to S9, one
 *         without a port. */
static const char *node_plane(void)
{
    static plane_t p;
    static const plane_key_t k_at[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_FLAP_L1,
        PLANE_K_FLAP_R1, PLANE_K_ELEVATOR_1, PLANE_K_RUDDER_1,
        PLANE_K_AIRBRAKE_L, PLANE_K_AIRBRAKE_R, PLANE_K_OTHER_1,
        PLANE_K_OTHER_2,
    };
    (void)plane_init(&p, PLANE_GLIDER);
    (void)plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u);
    (void)plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_CROSS);
    (void)plane_set_count(&p, PLANE_ASK_OTHERS, 2u);
    (void)plane_set_node(&p, NODE_ADDR, "RSN9 DISCUS");
    for (unsigned i = 0u; i < sizeof(k_at) / sizeof(k_at[0]); ++i) {
        char id[24];
        (void)snprintf(id, sizeof(id), "KST_X10-0010%u", i);
        fit(&p, k_at[i], id, i < 9u ? i + 1u : PLANE_PORT_NONE);
        (void)snprintf(id, sizeof(id), "Servos/KST_X10-0010%u", i);
        pcard_dir(id);
    }
    goal(&p, PLANE_G_AILERONS, 200u, 120u, 45u);
    pcard_plane("ASW 28", &p);
    return "ASW 28";
}

/** @brief The node as its frames show it: linked, bonded, everything off. */
static void node_view(bool accepted)
{
    srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = v.win_fresh = true;
    v.bond = (uint8_t)SRVB_BONDED;
    v.f.board = OUTBIND_BOARD_RSN9;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.flags = (uint16_t)(RCNODE_SF_IOMCU
                           | (accepted ? RCNODE_SF_ACCEPTED : 0u));
    v.f.fitted = 0x01FFu;
    v.win_st = SRV_WINS_ON;
    srvn_screen_set_view(&v, 1000u);
}

/** @brief A view of a batch on a servo node.
 *  @param what The view behind "node-".  @param name The plane. */
static void pose_node(const char *what, const char *name)
{
    node_view(strcmp(what, "accept") != 0);
    if (strcmp(what, "runs-other") == 0) {
        settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
        settings_set_text(SET_TEXT_SNODE_NAME, "RSN9 ASW");
    }
    open_plane(name);
    tap_part(PLANE_C_BATCH, 0);
    if (strncmp(what, "runs", 4) == 0) {
        return;
    }
    tap_part(PLANE_C_START, 0);
    frames(6);
    plane_batch_t *b = &pb.b;
    pb.on = strcmp(what, "accept") == 0;
    if (strcmp(what, "center") == 0) {
        rows_ok(false);
        (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "S1-S9");
        (void)pb_node_rows(true);
    } else if (strcmp(what, "note") == 0 || strcmp(what, "owed") == 0) {
        /* What a port had is not known, or waits at another node. */
        uint8_t note[SNP_NOTE_MAX] = { 1u };
        snp_note_t o;
        memset(&o, 0, sizeof(o));
        o.k = 4u;
        (void)snprintf(o.addr, sizeof(o.addr), "A0:B1:C2:7F:3A:22 P");
        servo_run_node_store(NULL, NULL, note,
                             what[0] == 'n' ? 1u : snp_note_put(&o, note));
        rows_ok(false);
        (void)snprintf(pb.row[0].value, sizeof(pb.row[0].value), "S1-S9");
        if (what[0] == 'n') {
            srv_view_t v = *srvn_screen_view();
            v.f.flags |= RCNODE_SF_RUN_FREE;
            srvn_screen_set_view(&v, 1000u);
            (void)pb_node_rows(true);
        } else {
            row_ok("RUN", TR(PB_T_REFUSED_N));
            pb.row[3].bad = true;
            (void)snprintf(pb.row[3].why, sizeof(pb.row[3].why), "%s",
                           servo_run_node_owed());
        }
    } else if (strcmp(what, "ready") == 0) {
        b->all = false;
        b->key = PLANE_K_AILERON_R1;
        b->step = (uint8_t)PLANE_STEP_READY;
        rows_ok(true);
        /* As the screen leaves a row out for the amber one's reason. */
        --pb.rows;
        memmove(&pb.row[1], &pb.row[2],
                (size_t)(pb.rows - 1u) * sizeof(pb.row[0]));
        (void)pb_node_rows(false);
    } else if (strcmp(what, "wire") == 0) {
        plane_batch_rewire(b, 0x01FFu);
    } else if (strcmp(what, "plug") == 0) {
        b->all = false;
        b->key = PLANE_K_OTHER_2;
        b->step = (uint8_t)PLANE_STEP_PLUG;
        pb.plug = 7u;
    } else if (strcmp(what, "unseen") == 0) {
        b->all = false;
        b->key = PLANE_K_AILERON_R1;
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
static void pose_batch(const char *what, const char *name)
{
    if (strncmp(what, "node-", 5) == 0) {
        pose_node(what + 5, name);
        return;
    }
    if (strcmp(what, "runs-carrier") == 0) {
        ui_board_set(OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    }
    open_plane(name);
    if (strcmp(what, "plane") == 0) {
        return;
    }
    tap_part(PLANE_C_BATCH, 0);
    if (strncmp(what, "runs", 4) == 0) {
        pb.starting = strcmp(what, "runs-writing") == 0;
        if (strcmp(what, "runs-narrow") == 0) {
            tap_part(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
            tap_part(PLANE_C_PULSES, (int)PLANE_PULSES_NARROW);
        }
        if (strcmp(what, "runs-lost") == 0) {
            pb.pulses = (uint8_t)PLANE_PULSES_COUNT;
        }
        if (strcmp(what, "runs-limit") == 0) {
            tap_part(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
        }
        return;
    }
    tap_part(PLANE_C_START, 0);
    frames(6);
    if (strncmp(what, "again", 5) == 0) {
        pb.on = false;
        result_at(at(PLANE_K_AILERON_L1), PLANE_PASSED, 199, -121, 0u);
        plane_ctl_edited();
        plane_ctl_ask_save(false);
        frames(4);
        pl_go(PLANE_PAGE_PLANE);
        if (strcmp(what, "again-bad") == 0) {
            char path[PLANE_BATCH_PATH_SIZE];
            (void)plane_batch_path(path, sizeof(path), name, 1u);
            pcard_put(path, "rcbench batch, format 1\n", 24u);
        }
        tap_part(PLANE_C_BATCH, 0);
        frames(4);
        return;
    }
    pose_step(what);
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
    const char *name = strncmp(what, "batch-node-", 11) == 0 ? node_plane()
                       : strncmp(what, "batch-", 6) == 0     ? batch_plane()
                                                             : NULL;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(8);
    if (strncmp(what, "batch-", 6) == 0) {
        pose_batch(what + 6, name);
        plane_screen_invalidate();
        return;
    }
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
