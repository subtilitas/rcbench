/**
 * @file
 * @brief What a step's run needs: its configuration for servo_run.h, and the
 *        READY rows that say what is met and what keeps the hold back.  See
 *        plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "servo_ready_int.h"
#include "srvn_test_run.h"
#include "prog_choice.h"
#include "settings.h"

const char *pb_run_why(plane_run_t run)
{
    return (run == PLANE_RUN_TEST && !pb_on_node() && prog_choice_carrier())
               ? TR(PB_NO_TEST) : NULL;
}

bool pb_asks_maker(void)
{
    const plane_row_t *r = pb_row_now();
    return plane_ctl_batch()->writes
           && (r->maker == (uint8_t)PLANE_MAKER_NONE
               || r->maker == (uint8_t)PLANE_MAKER_OTHER)
           && !r->ident.known && !servo_ident_named(r->servo);
}

bool pb_shows_maker(void)
{
    return pb_asks_maker() && !pb_node_owes();
}

servo_run_profile_t pb_profile(uint8_t pulses)
{
    servo_run_profile_t f = { 0 };
    if (!servo_run_profile(pulses, &f)) {
        (void)servo_run_profile((uint8_t)PLANE_PULSES_STANDARD, &f);
    }
    return f;
}

const char *pb_pulse_why(uint8_t run, uint8_t pulses)
{
    const servo_run_profile_t f = pb_profile(pulses);
    if (run == (uint8_t)PLANE_RUN_TEST && pb_on_node()
        && pulses != (uint8_t)PLANE_PULSES_STANDARD
        && pulses < (uint8_t)PLANE_PULSES_COUNT) {
        return TR(PB_PULSE_TEST_N); /* its channel goes 1000 to 2000us */
    }
    return run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                   && (f.min_us > 1000u || f.max_us < 2000u)
               ? TR(PB_PULSE_RAUTO) : NULL;
}

const char *pb_pulse_text(uint8_t pulses, char *buf, size_t n)
{
    const servo_run_profile_t f = pb_profile(pulses);
    (void)snprintf(buf, n, "%u/%u/%uus", (unsigned)f.min_us,
                   (unsigned)f.center_us, (unsigned)f.max_us);
    return buf;
}

bool pb_steep(void)
{
    return servo_run_node_tilt() > PLANE_TILT_DEG;
}

/** @brief The axis a position without a direction starts with: the last one
 *         learned on this plane, else the setting's.  The first move shows the
 *         hinge line, and the angle is about that from there on.
 * @param p The plane.
 * @return The axis, 0 for X or 1 for Y
 */
static uint8_t axis_guess(const plane_t *p)
{
    uint8_t axis = (uint8_t)settings_get_int(SET_NOD_AXIS);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        axis = p->pos[k].learned.known ? p->pos[k].learned.axis : axis;
    }
    return axis;
}

/**
 * @brief The family a run asks for: the one a person chose, else read.
 * @param r The position's row of the batch.
 * @return The programmer's family; SERVO_RUN_FAMILY_READ to read it from the
 *         servo
 */
static uint8_t family_of(const plane_row_t *r)
{
    return (r->maker != (uint8_t)PLANE_MAKER_NONE && !r->ident.known)
               ? (uint8_t)(r->maker - 1u) : SERVO_RUN_FAMILY_READ;
}

/**
 * @brief RUDDER AUTO's part: the goals, the axis and the first move.
 * @param c   The configuration to fill; the goals, tolerance, length and
 *            angle source are set.
 * @param p   The plane.
 * @param key The position.
 * @return false when the position's group has no goals
 */
static bool cfg_rauto(servo_run_cfg_t *c, const plane_t *p, plane_key_t key)
{
    plane_goals_t g;
    const plane_learned_t *l = &p->pos[key].learned;
    if (!plane_goals(p, plane_group(key), &g)) {
        return false;
    }
    if (!plane_rauto_targets(p, key, c->goal_deg)) {
        /* Which end is up is known after the first move alone:
         * servo_run_answer_move() puts them in their order. */
        c->goal_deg[0] = (float)g.throw_ddeg[PLANE_THROW_UP] / 10.0f;
        c->goal_deg[1] = (float)g.throw_ddeg[PLANE_THROW_DOWN] / 10.0f;
    }
    uint8_t order[3];
    servo_ident_order(p->pos[key].servo, order);
    const plane_row_t *r = &plane_ctl_batch()->row[key];
    const uint8_t fam = r->ident.known ? r->ident.family
                        : (r->maker != (uint8_t)PLANE_MAKER_NONE)
                            ? (uint8_t)(r->maker - 1u) : order[0];
    /* A Hitec servo has no pulse registers to hold a reserve. */
    c->reserve_pct = (fam == 0u) ? g.reserve_pct : 0u;
    c->tol_deg = (float)g.tol_ddeg / 10.0f;
    c->length_mm = (float)g.length_mm;
    c->angle = (servo_run_angle_t){
        .own = true, .src = (uint8_t)SERVO_ANGLE_NODE,
        .axis = l->known ? l->axis : axis_guess(p),
        .neg = l->known && l->neg,
    };
    c->ask_move = true;
    return true;
}

/** @brief The configuration of the step's run.  @return false for one it
 *         cannot be made for: a READY row says why.
 * @param c      Receives the configuration.
 * @param center true for a CENTER step, false for the run itself.
 */
static bool make_cfg(servo_run_cfg_t *c, bool center)
{
    const plane_t *p = plane_ctl_plane();
    const plane_key_t key = pb.b.key;
    const plane_row_t *r = pb_row_now();
    memset(c, 0, sizeof(*c));
    c->port = (uint8_t)plane_batch_port(&pb.b);
    c->node = c->node_prep = pb_on_node();
    memcpy(c->servo_id, p->pos[key].servo, sizeof(c->servo_id));
    /* The batch's own pulses, never the ones SERVO was left on. */
    c->profile = pb_profile(plane_ctl_batch()->pulses);
    if (pb_fine_step()) {
        pb_fine_cfg(c);
        return true;
    }
    if (center) {
        c->kind = SERVO_RUN_CENTER;
        return true;
    }
    if (pb_asks_maker()) {
        return false;
    }
    if (p->run == (uint8_t)PLANE_RUN_TEST) {
        c->kind = SERVO_RUN_TEST;
        c->supply_mv = (uint16_t)(p->pos[key].supply_dv * 100u);
        c->hv = c->supply_mv > 6000u;
        if (c->node) {              /* its channel's range: STANDARD alone */
            memset(&c->profile, 0, sizeof(c->profile));
            c->node_test = (servo_run_node_test_t){
                .own = true, .move = (uint8_t)SNT_MOVE_ONE, .sag_mv = 500u };
        }
        return true;
    }
    /* A search goes on without an answer: KST's programmer alone is asked,
     * and no other maker's after it. */
    c->family = plane_ctl_batch()->writes ? family_of(r) : 0u;
    c->compare = plane_ctl_batch()->writes;
    if (c->compare && r->ident.known) {
        c->want = r->ident;
    }
    if (p->run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        c->kind = SERVO_RUN_LIMIT;
        c->program = plane_ctl_batch()->writes;
        return true;
    }
    c->kind = SERVO_RUN_RAUTO;
    return cfg_rauto(c, p, key);
}

/** @brief The configuration goes; what it stands in for comes back in the
 *         next frames. */
void pb_drop_cfg(void)
{
    if (pb.set) {
        servo_run_release();
        pb.set = false;
    }
    ui_hold_reset(&pb.hold);
}

/** @brief Whether the step has a run, and that run is a CENTER. */
bool pb_wants(bool *center)
{
    const plane_step_t s = pb_step();
    *center = s == PLANE_STEP_CENTER || s == PLANE_STEP_CENTERING;
    return *center || pb_fine_step() || s == PLANE_STEP_READY || s == PLANE_STEP_RUNNING;
}

/** @brief The step's configuration in force; another one's goes first. */
void pb_cfg_tick(void)
{
    bool center = false;
    const bool want = pb_wants(&center) && pb.on
                      && (pb_node_why() == NULL || pb_driven());
    if (pb.set && (!want || pb.set_key != pb.b.key || !servo_run_own()
                   || (pb.set_kind == (uint8_t)SERVO_RUN_FINE)
                          != pb_fine_step()
                   || (pb.set_kind == (uint8_t)SERVO_RUN_CENTER) != center)) {
        pb_drop_cfg();
    }
    if (pb_driven() && !pb.set && !pb.chain) {
        pb_run_lost();
        return;
    }
    if (!want || pb.set || servo_run_own()) {
        return;
    }
    servo_run_cfg_t c;
    pb.set_err = (uint8_t)SERVO_RUN_CFG_OK;
    if (!make_cfg(&c, center)) {
        return;
    }
    pb.set_err = (uint8_t)servo_run_configure(&c);
    if (pb.set_err == (uint8_t)SERVO_RUN_CFG_OK) {
        pb.set = true;
        pb.ran = false;
        pb.set_key = pb.b.key;
        pb.set_kind = (uint8_t)c.kind;
        pb.set_axis = c.angle.axis;
    }
}

/* ---------------------------------------------------------- the READY rows */

/** @brief A row more. */
pb_check_t *pb_check(const char *label, const char *why, bool bad)
{
    static pb_check_t past;
    pb_check_t *r = (pb.rows < PB_ROWS) ? &pb.row[pb.rows++] : &past;
    memset(r, 0, sizeof(*r));
    r->label = label;
    (void)snprintf(r->why, sizeof(r->why), "%s", (why != NULL) ? why : "");
    r->bad = bad;
    return r;
}

/** @brief The goals of the position's group as "20.0° / 12.0°". */
static void goals_row(void)
{
    const plane_t *p = plane_ctl_plane();
    plane_goals_t g;
    if (plane_goals(p, plane_group(pb.b.key), &g)) {
        pb_check_t *r = pb_check(TR(PL_ANGLES_ONE), NULL, false);
        (void)snprintf(r->value, sizeof(r->value), "%.1f° / %.1f°",
                       (double)g.throw_ddeg[0] / 10.0,
                       (double)g.throw_ddeg[1] / 10.0);
    } else {
        pb_check_t *r = pb_check(TR(PL_ANGLES_ONE), TR(PB_NO_GOALS), true);
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_NOT_SET));
    }
}

/** @brief The card's row: a result that is not on it keeps the next hold
 *         back. */
static void card_row(void)
{
    const bool busy = pb.owed || pb.saving != (uint8_t)PB_SAVE_NONE;
    const bool failed = pb.failed != (uint8_t)PLANE_ST_OK;
    const char *why = !plane_ctl_mounted()
                          ? (busy || failed ? TR(PB_LOST) : TR(PL_NO_CARD))
                      : failed && pb.failed != (uint8_t)PLANE_ST_NO_CARD
                          ? pl_store_text((plane_st_t)pb.failed)
                      : failed ? TR(PB_NOT_KEPT)
                               : NULL;
    pb_check_t *r = pb_check(TR(PB_L_CARD), why != NULL ? why
                                         : busy ? TR(PB_WRITING) : NULL,
                          why != NULL || busy);
    (void)snprintf(r->value, sizeof(r->value), "%s",
                   !plane_ctl_mounted() ? TR(PB_T_NO_CARD)
                   : why != NULL        ? TR(PB_T_NOT_SAVED)
                   : busy               ? TR(PB_T_WRITING)
                                        : TR(SET_SAVED));
}

/** @brief The words of a surface too steep.  @param r the row */
static void steep_row(pb_check_t *r)
{
    (void)snprintf(r->why, sizeof(r->why), "%s", TR(PB_LAY_LEVEL));
    (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_STEEP));
    r->level = true;
}

/** @brief What servo_run.h says keeps the start back, and its warnings. */
static void run_rows(void)
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t all = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    const size_t n = (all < SERVO_RUN_WHY_MAX) ? all : SERVO_RUN_WHY_MAX;
    for (size_t i = 0u; i < n; ++i) {
        if (w[i].by_start
            || (w[i].why == TR(RA_NO_ZERO) && servo_run_zero())) {
            continue;           /* the run takes its own at PULSE CENTER */
        }
        if (strcmp(w[i].why, pb.row[0].why) == 0) {
            continue;           /* PORT says it already */
        }
        pb_check_t *r = pb_check(w[i].part[0] != '\0' ? w[i].part : "RUN",
                              w[i].why, !w[i].warn);
        r->warn = w[i].warn;
        r->waits = w[i].waits;
        if (w[i].why == TR(RA_NODE_STEEP)) {
            /* SERVO's longer tag cuts the labels of this card. */
            steep_row(r);
        } else {
            (void)ready_tag(w[i].why, r->value, sizeof(r->value));
        }
    }
}

/** @brief How many characters of a port's name stand once before several:
 *         "J1-" of "J1-4", "GPIO " of "GPIO 13".
 *  @param name The name.  @return 0 for one without such a word. */
static size_t connector(const char *name)
{
    const char *end = strpbrk(name, "- ");
    return end != NULL ? (size_t)(end - name) + 1u : 0u;
}

void pb_ports_text(uint16_t ports, char *b, size_t n)
{
    size_t at = 0u;
    unsigned from = 0u;             /* the first of a run of ports, 0 none */
    char last[12] = "";             /* the name written last */
    b[0] = '\0';
    for (unsigned row = 0u; row <= pb.b.ports; ++row) {
        /* One past the last: ends a run. */
        const unsigned port = (row < pb.b.ports)
                                  ? pl_port_at(row, pb.b.ports) : row + 1u;
        const bool in = row < pb.b.ports
                        && (ports & (1u << (port - 1u))) != 0u;
        if (in && from == 0u) {
            from = port;
        }
        /* The bench's 4 one by one, a node's 9 as S1-S4 S6. */
        if (from == 0u || (in && pb_on_node())) {
            continue;
        }
        const unsigned to = pb_on_node() ? port - 1u : port;
        char a[12], z[12];
        (void)pl_port_text(plane_ctl_plane(), from, a, sizeof(a));
        (void)pl_port_text(plane_ctl_plane(), to, z, sizeof(z));
        const size_t same = pb_on_node() ? 0u : connector(a);
        const bool on = same != 0u && strncmp(last, a, same) == 0;
        const int k = snprintf(b + at, n - at, to != from ? "%s%s-%s" : "%s%s",
                               on ? "/" : at > 0u ? " " : "",
                               on ? a + same : a, z);
        memcpy(last, a, sizeof(last));
        at = (k > 0 && (size_t)k < n - at) ? at + (size_t)k : at;
        from = 0u;
    }
}

/** @brief The ports the hold drives: the position's, or every one of the
 *         row before the first servo.  Red with the reason where one of them
 *         gives no pulse. */
static void port_row(void)
{
    uint16_t ports = 0u;
    for (unsigned i = 0u; i < pb.b.ports; ++i) {
        const plane_key_t key = pb.b.at[i];
        if (key < PLANE_KEYS
            && (pb.b.all && !pb_fine_step() ? pb.b.waits[key]
                                            : key == pb.b.key)) {
            ports |= (uint16_t)(1u << i);
        }
    }
    const char *why = NULL;
    for (unsigned i = 0u; !pb_on_node() && i < pb.b.ports && why == NULL; ++i) {
        why = (ports & (1u << i)) != 0u ? servo_run_port_refusal(i + 1u) : NULL;
    }
    pb_check_t *r = pb_check(TR(PL_PORT), why, why != NULL);
    if (why != NULL) {
        (void)ready_tag(why, r->value, sizeof(r->value));
    } else {
        pb_ports_text(ports, r->value, sizeof(r->value));
    }
}

/** @brief The pulses every servo of the batch gets; amber when they are not
 *         a standard servo's. */
static void pulse_row(void)
{
    static const ui_text_id_t k_name[PLANE_PULSES_COUNT] = {
        TX_PB_PU_STANDARD, TX_PB_PU_NARROW, TX_PB_PU_WIDE,
    };
    const uint8_t pulses = plane_ctl_batch()->pulses;
    char why[128] = "";
    if (pulses != (uint8_t)PLANE_PULSES_STANDARD) {
        (void)snprintf(why, sizeof(why), TR(PB_PULSE_WHY),
                       ui_tr(k_name[pulses]));
    }
    pb_check_t *r = pb_check(TR(PB_L_PULSE), why, false);
    r->warn = why[0] != '\0';
    (void)pb_pulse_text(pulses, r->value, sizeof(r->value));
}

/** @brief RUDDER AUTO: which way the surface goes at PULSE MIN, or that the
 *         run asks. */
static void way_row(void)
{
    const plane_learned_t *l = pb_way_now();
    pb_check_t *r = pb_check(TR(PB_L_WAY), NULL, false);
    if (!l->known) {
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_WAY_ASKS));
        return;
    }
    const servo_run_profile_t f = pb_profile(plane_ctl_batch()->pulses);
    char buf[32];
    (void)snprintf(r->value, sizeof(r->value), "%uus: %s", (unsigned)f.min_us,
                   pb_label(PLANE_C_WAY, l->at_1000us, buf, sizeof(buf)));
}

/** @brief RUDDER AUTO: the node's face too far off level, unless the run's
 *         own rows say so of the axis it reads. */
static void level_row(void)
{
    if (!pb_steep()) {
        return;
    }
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (pb.row[i].level) {
            return;
        }
    }
    steep_row(pb_check(TR(RDY_ANGLE), NULL, true));
}

/** @brief The port of the servo plugged in whose own voltage is the lowest and
 *         under the run's highest, once that is over the 5.0V of every run
 *         but TEST; a skipped servo is plugged in too.
 *  @param top   The highest, 0.1V.
 *  @param least Receives that servo's own, 0.1V.
 *  @return bit 0 port 1; 0 for none. */
static uint16_t low_port(unsigned top, unsigned *least)
{
    uint16_t low = 0u;
    *least = top;
    for (unsigned i = 0u; top > PB_RUN_DV && i < pb.b.ports; ++i) {
        const plane_key_t key = pb.b.at[i];
        const unsigned own =
            key < PLANE_KEYS ? plane_ctl_plane()->pos[key].supply_dv : 0u;
        if (own != 0u && own < *least) {
            *least = own;
            low = (uint16_t)(1u << i);
        }
    }
    return low;
}

/** @brief Every port with a servo.  @return bit 0 port 1 */
static uint16_t ports_in(void)
{
    uint16_t in = 0u;
    for (unsigned i = 0u; i < pb.b.ports; ++i) {
        in |= (uint16_t)(pb.b.at[i] < PLANE_KEYS ? 1u << i : 0u);
    }
    return in;
}

/** @brief Why SUPPLY is red or amber.
 *  @param f   What the hold switches on.
 *  @param why Receives the reason, "" for none.  @param n Its size.
 *  @return true for red. */
static bool supply_why(const servo_run_feed_t *f, char *why, size_t n)
{
    /* A measured 6.04V is a supply set to 6.0V. */
    const unsigned top = (f->top_mv + 50u) / 100u;
    unsigned least = 0u;
    const uint16_t low = f->switched ? low_port(top, &least) : 0u;
    char ports[24];
    pb_ports_text(low != 0u ? low : ports_in(), ports, sizeof(ports));
    why[0] = '\0';
    if (low != 0u) {
        const bool steps =
            plane_ctl_plane()->pos[pb.b.key].supply_dv == 0u;
        (void)snprintf(why, n, steps ? TR(PB_HV_LOW_STEP) : TR(PB_HV_LOW),
                       ports, least / 10u, least % 10u, top / 10u, top % 10u);
    } else if (top > PB_STD_DV) {
        (void)snprintf(why, n, TR(PB_HV_WHY), top / 10u, top % 10u, ports);
    } else if (f->on_mv != 0u) {
        const unsigned on = (f->on_mv + 50u) / 100u;
        const unsigned to = (f->first_mv + 50u) / 100u;
        (void)snprintf(why, n, TR(PB_ON_WHY), on / 10u, on % 10u, to / 10u,
                       to % 10u);
    }
    return low != 0u;
}

/** @brief The voltages the hold puts on every servo plugged in, as they share
 *         the supply.  A node's RAIL ON names the 5.0V of the runs but
 *         TEST. */
static void supply_row(void)
{
    servo_run_feed_t f;
    pb.feed[0] = '\0';
    if (!pb.set || !servo_run_feeds(&f)
        || (pb_on_node() && servo_run_kind() != SERVO_RUN_TEST)) {
        return;
    }
    char why[sizeof(pb.row[0].why)];
    const bool bad = supply_why(&f, why, sizeof(why));
    pb_check_t *r = pb_check(TR(PB_L_SUPPLY), why, bad);
    const bool hv = !bad && why[0] != '\0';
    r->warn = hv;
    r->keep = true;
    (void)snprintf(r->value, sizeof(r->value), "%s", f.text);
    if (f.on_mv != 0u && servo_run_kind() != SERVO_RUN_TEST) {
        const unsigned on = (f.on_mv + 50u) / 100u;
        (void)snprintf(r->value, sizeof(r->value), TR(PB_T_ON_AT), f.text,
                       on / 10u, on % 10u);
    }
    if (f.silent != NULL && !bad && !hv) {
        /* What feeds the servos may be live: have a look. */
        r->warn = true;
        (void)snprintf(r->why, sizeof(r->why), "%s", f.silent);
    }
    /* A measured rail moves by itself: over 6.0V or not is what counts. */
    (void)snprintf(pb.feed, sizeof(pb.feed), "%s",
                   f.switched ? r->value : hv ? "HV" : "RAIL");
    r->live = f.on;
    if (f.on && (f.on_mv == 0u || servo_run_kind() == SERVO_RUN_TEST)) {
        (void)snprintf(r->value, sizeof(r->value), "%s %s", ui_on_off(1),
                       f.text);
    }
}

/** @brief READY's rows as many as its card has room for, over the maker's
 *         buttons or over the reason of a row: those that hold nothing back
 *         and warn of nothing go first, the card's before the last; then, with
 *         the hold grey by another row, those that only warn. */
static void rows_fit(void)
{
    if (pb.b.step != (uint8_t)PLANE_STEP_READY) {
        return;
    }
    int lines = 0;
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        if (pb.row[i].bad || pb.row[i].warn) {
            const int w = gfx_text_width(UI_FONT_BAND, pb.row[i].why, 1);
            const int n = (w + PL_RW - 81) / (PL_RW - 80);
            lines = (n > lines) ? n : lines;
        }
    }
    const int room = pb_check_room(lines);
    while ((int)pb.rows > room) {
        int out = -1;
        for (int i = 0; i < (int)pb.rows; ++i) {
            if (!pb.row[i].bad && !pb.row[i].warn && !pb.row[i].keep
                && (out < 0 || pb.row[out].label != TR(PB_L_CARD))) {
                out = i;
            }
        }
        for (int i = 0; out < 0 && i < (int)pb.rows; ++i) {
            out = (!pb.row[i].bad && !pb.row[i].keep) ? i : -1;
        }
        for (int i = 0; out < 0 && i < (int)pb.rows; ++i) {
            out = pb.row[i].bad ? -1 : i;
        }
        if (out < 0) {
            return;             /* each of them keeps the hold back */
        }
        --pb.rows;
        memmove(&pb.row[out], &pb.row[out + 1],
                (size_t)(pb.rows - out) * sizeof(pb.row[0]));
    }
}

/** @brief Why the step's configuration was refused. */
static void refused_row(void)
{
    const bool busy = pb.set_err == (uint8_t)SERVO_RUN_CFG_ARMED
                      || pb.set_err == (uint8_t)SERVO_RUN_CFG_BUSY;
    char why[PB_WHY_SIZE];
    if (pb.set_err == (uint8_t)SERVO_RUN_CFG_HELD) {
        (void)snprintf(why, sizeof(why), TR(PB_SET_HELD),
                       ui_setting_label(servo_run_cfg_held()));
    } else {
        (void)snprintf(why, sizeof(why), "%s",
                       busy ? TR(PB_BUSY) : TR(PB_HELD));
    }
    pb_check_t *r = pb_check("RUN", why, true);
    (void)snprintf(r->value, sizeof(r->value), TR(PB_T_REFUSED),
                   (unsigned)pb.set_err);
}

/** @brief FINE CENTER's rows, 3 at most: the port, the pulses, the supply or
 *         a node's RAIL ON, and what keeps the hold back before them where
 *         there is no room for all. */
static void fine_rows(void)
{
    port_row();
    card_row();
    if (!pb.row[pb.rows - 1u].bad) {
        --pb.rows;
    }
    pulse_row();
    supply_row();
    if (!pb_node_rows(false)) {
        /* Without its node there is nothing more to say. */
    } else if (pb.set) {
        run_rows();
    } else if (pb.set_err != (uint8_t)SERVO_RUN_CFG_OK) {
        refused_row();
    }
    while (pb.rows > 3u) {
        unsigned out = pb.rows - 1u;
        while (out > 0u && (pb.row[out].bad || pb.row[out].keep)) {
            --out;
        }
        out = pb.row[out].bad ? pb.rows - 1u : out;
        --pb.rows;
        memmove(&pb.row[out], &pb.row[out + 1u],
                (pb.rows - out) * sizeof(pb.row[0]));
    }
}

/** @brief ANGLE: what the node turned since READY opened.  A new
 *         configuration has no zero, and run_rows() takes the first reading
 *         for it; the run takes its own at PULSE CENTER. */
static void angle_row(void)
{
    const double deg = (double)pb.st.angle_deg;
    pb_check_t *r = pb_check(TR(RDY_ANGLE), NULL, false);
    (void)snprintf(r->value, sizeof(r->value), TR(PB_T_ANGLE),
                   fabs(deg) < 9.95 ? 1 : 0, deg);
}

/** @brief ANGLE of a LIMIT RUN or a TEST whose angle source is on and gives
 *         no answer, amber: the run goes without angles. */
static void silent_row(void)
{
    char why[PB_WHY_SIZE];
    (void)snprintf(why, sizeof(why), TR(PB_NO_ANGLES_WHY), pb.st.source);
    pb_check_t *r = pb_check(TR(RDY_ANGLE), why, false);
    r->warn = true;
    (void)snprintf(r->value, sizeof(r->value), "%s", TR(RDY_TAG_NO_READING));
}

/** @brief READY's rows for the step now. */
void pb_rows_tick(void)
{
    bool center = false;
    pb.rows = 0u;
    if (!pb_wants(&center) || pb_driven()) {
        return;
    }
    if (pb_fine_step()) {
        fine_rows();
        return;
    }
    port_row();
    card_row();
    if ((center || pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO) && !pb_on_node()
        && !pb.row[pb.rows - 1u].bad) {
        --pb.rows;              /* its place is SUPPLY's below */
    }
    pulse_row();
    if (!center && pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        goals_row();
        way_row();
    }
    supply_row();
    if (!center && pb_shows_maker()) {
        pb_check_t *r = pb_check(TR(PB_L_MAKER), TR(PB_MAKER_WHY), true);
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_CHOOSE));
    }
    if (!pb_node_rows(center)) {
        rows_fit();
        return;
    }
    if (pb.set) {
        run_rows();
        const uint8_t rows = pb.rows;
        if (!center && pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
            level_row();
        }
        if (!center && pb.st.angle && pb.rows == rows) {
            angle_row();
        }
        if (!center && pb.st.no_angles) {
            silent_row();
        }
    } else if (pb.set_err != (uint8_t)SERVO_RUN_CFG_OK) {
        refused_row();
    }
    rows_fit();
}

bool pb_ready(void)
{
    if (!pb.set || pb.rows == 0u || pb_driven() || pb_node_accept()
        || (pb.only && pb_step() == PLANE_STEP_CENTER)) {
        return false;
    }
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        if (pb.row[i].bad) {
            return false;
        }
    }
    return true;
}
