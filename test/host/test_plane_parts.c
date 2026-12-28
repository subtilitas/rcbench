/**
 * @file
 * @brief No two live controls of the batch's pages meet, in any state and in
 *        English and German: RUNS, every step of BATCH, and what covers them.
 *
 * The failure this is about: a button over another one, so that a tap on it
 * answers a question nobody saw, such as a servo's maker.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "servo_node_prep.h"
#include "servo_run.h"
#include "srv_bond.h"
#include "srvn_screen.h"
#include "../../shared/ui/servo_node/servo_node_prep_test.h"

/** @brief Where the plane is, and how its node stands. */
typedef enum {
    AT_BENCH = 0, /**< the bench */
    AT_NODE,      /**< its node, linked and accepted */
    AT_ACCEPT,    /**< its card is not held */
    AT_AWAY,      /**< not linked */
    AT_OTHER,     /**< another node is bound */
    AT_OWED,      /**< a port waits to go back */
    AT_NOTE,      /**< a note does not read */
    AT_COUNT
} at_t;

/** @brief One state, for the line of a failure. */
static char s_what[160];

/** @brief Every pair of what shows, each inside the panel's body. */
static unsigned apart(void)
{
    plane_part_t p[PL_PARTS_MAX];
    const int n = pl_parts(p);
    for (int i = 0; i < n; ++i) {
        const gfx_rect_t a = p[i].r;
        CHECK(a.x >= 0 && a.y >= 0 && a.x + a.w <= UI_PANEL_W);
        for (int j = 0; j < i; ++j) {
            const gfx_rect_t b = p[j].r;
            if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h
                && b.y < a.y + a.h) {
                T_FAIL("%s: control %u %d on control %u %d", s_what,
                       p[i].id, p[i].arg, p[j].id, p[j].arg);
            }
        }
    }
    return (unsigned)n;
}

static bool keep_none(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    (void)note;
    (void)n;
    return true;
}

/** @brief The plane, all of its servos set, at @p at. */
static void place(at_t at)
{
    static plane_t p;
    p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 2u), PLANE_OK);
    if (at != AT_BENCH) {
        CHECK_EQ(plane_set_node(&p, ADDR, "rcbench-srv-3A10"), PLANE_OK);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&p, keys);
    for (size_t i = 0u; i < n; ++i) {
        char id[24];
        (void)snprintf(id, sizeof(id), "ACME-%05u", (unsigned)i);
        CHECK_EQ(plane_set_servo(&p, keys[i], id, NULL), PLANE_OK);
    }
    *plane_ctl_edit() = p;
    bind_node();
    settings_set_text(SET_TEXT_SNODE_ADDR,
                      at == AT_OTHER ? "A0:B1:C2:7F:3A:77 P" : ADDR);
    srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.fresh = v.win_fresh = v.pw_fresh = at != AT_AWAY;
    v.win_st = (uint8_t)SRV_WINS_ON;
    v.bond = (uint8_t)SRVB_BONDED;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.flags = (uint16_t)(RCNODE_SF_IOMCU
                           | (at != AT_ACCEPT ? RCNODE_SF_ACCEPTED : 0u));
    srvn_screen_set_view(&v, 1000u);
    uint8_t note[SNP_NOTE_MAX] = { 1u };
    snp_note_t o;
    memset(&o, 0, sizeof(o));
    o.k = 4u;
    (void)snprintf(o.addr, sizeof(o.addr), "A0:B1:C2:7F:3A:22 P");
    const size_t len = at == AT_OWED ? snp_note_put(&o, note)
                       : at == AT_NOTE ? 1u : 0u;
    servo_run_node_store(keep_none, NULL, note, len);
}

/** @brief One state of a step. */
static void pose(plane_step_t step, plane_run_t run, unsigned bits)
{
    plane_t *p = plane_ctl_edit();
    plane_batch_data_t *d = plane_ctl_batch();
    memset(&pb, 0, sizeof(pb));
    memset(d, 0, sizeof(*d));
    const plane_key_t at = PLANE_K_FLAP_L1;
    p->run = (uint8_t)run;
    p->batch = 1u;
    d->number = 1u;
    d->run = (uint8_t)run;
    d->writes = (bits & 1u) != 0u;
    d->pulses = (uint8_t)((bits & 2u) != 0u ? PLANE_PULSES_WIDE
                                            : PLANE_PULSES_STANDARD);
    p->pos[at].supply_dv = 84u;
    p->pos[at].state = (uint8_t)((bits & 4u) != 0u ? PLANE_PASSED
                                                    : PLANE_OPEN);
    p->pos[at].learned.known = (bits & 8u) != 0u;
    pb.on = true;
    pb.run = (uint8_t)run;
    pb.writes = d->writes;
    pb.failed = (uint8_t)((bits & 16u) != 0u ? PLANE_ST_NO_CARD
                                             : PLANE_ST_OK);
    pb.b.step = (uint8_t)step;
    pb.b.key = at;
    pb.b.ports = (uint8_t)pl_ports();
    for (unsigned i = 0u; i < sizeof(pb.b.at) / sizeof(pb.b.at[0]); ++i) {
        pb.b.at[i] = i == 0u ? at : PLANE_K_NONE;
    }
    pb.b.all = step == PLANE_STEP_CENTER && (bits & 32u) != 0u;
    if (step == PLANE_STEP_RUNNING || step == PLANE_STEP_CENTERING) {
        pb.ask = (bits & 32u) != 0u;
        pb.asked.kind = (bits & 4u) != 0u ? SERVO_ASK_MOVE : SERVO_ASK_SERVO;
    }
    pb_rows_tick();
}

TEST_CASE(no_two_controls_of_a_batch_meet)
{
    pcard_fresh();
    on_plane();
    plane_ctl_new(PLANE_GLIDER);
    unsigned seen = 0u, makers = 0u, leaves = 0u;
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int at = 0; at < (int)AT_COUNT; ++at) {
            place((at_t)at);
            pl_go(PLANE_PAGE_BATCH);
            for (int step = 0; step <= (int)PLANE_STEP_WIRE; ++step) {
                for (int run = 1; run <= 3; ++run) {
                    for (unsigned bits = 0u; bits < 64u; ++bits) {
                        pose((plane_step_t)step, (plane_run_t)run, bits);
                        (void)snprintf(s_what, sizeof(s_what),
                                       "lang %d at %d step %d run %d bits %u",
                                       lang, at, step, run, bits);
                        seen += apart();
                        const bool m = shows(PLANE_C_MAKER, 1);
                        const bool l = shows(PLANE_C_LEAVE_PORT, 0);
                        makers += m ? 1u : 0u;
                        leaves += l ? 1u : 0u;
                        CHECK(!m || !l);
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK(seen > 0u && makers > 0u && leaves > 0u);
    memset(&pb, 0, sizeof(pb));
}

TEST_CASE(no_two_controls_of_runs_or_of_what_covers_a_page_meet)
{
    pcard_fresh();
    on_plane();
    plane_ctl_new(PLANE_GLIDER);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int at = 0; at < (int)AT_COUNT; ++at) {
            place((at_t)at);
            for (int run = 1; run <= 3; ++run) {
                for (int file = 0; file <= (int)PB_FILE_BAD; ++file) {
                    pose(PLANE_STEP_NONE, (plane_run_t)run, 0u);
                    pb.on = false;
                    pb.file = (uint8_t)file;
                    pl_go(PLANE_PAGE_RUNS);
                    (void)snprintf(s_what, sizeof(s_what),
                                   "lang %d at %d RUNS %d file %d", lang, at,
                                   run, file);
                    CHECK(apart() > 0u);
                }
            }
            for (int page = 0; page <= (int)PLANE_PAGE_BATCH; ++page) {
                for (int pop = 0; pop <= (int)PLANE_POP_PAD; ++pop) {
                    pl_go((plane_page_t)page);
                    pl_v.pop = (uint8_t)pop;
                    (void)snprintf(s_what, sizeof(s_what),
                                   "lang %d at %d page %d pop %d", lang, at,
                                   page, pop);
                    (void)apart();
                    pl_v.pop = (uint8_t)PLANE_POP_NONE;
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(no_two_controls_of_a_batch_meet);
    RUN(no_two_controls_of_runs_or_of_what_covers_a_page_meet);
    return test_summary("plane_parts");
}
