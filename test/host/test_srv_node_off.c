/*
 * An OFF the servo node does not take (srv_node.h, SRV_OFF_LATE_MS), over
 * the scripted node of srv_rig.h.
 *
 * The failures this is about: an OFF repeated without end while nothing
 * says that the node's output is still on; an error before its 1000ms, a
 * second one for the same OFF, or none for the next; the OFF given up once
 * it is an error; an ARM or an ON that passes the late OFF, or stays owed
 * and goes minutes later; a late OFF that outlives its link.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "bench_pair.h"
#include "srv_accept.h"
#include "srv_pair.h"
#include "ui_text.h"

/* The host stack's and the node's passing answers: a full buffer. */
static const uint16_t k_passing[] = { 6u, 0x109u, 0x10Eu, 0x111u };

/* A SAFE node, linked, streaming, its rail on, its clock at @p at. */
static void up_at(rig_t *g, uint32_t at)
{
    rig_init(g);
    g->now = at;
    srv_node_init(&g->c);
    config(g, true, AR_ADDR);
    srv_node_radio(&g->c, IMU_RADIO_READY, g->now);
    g->old_node = false;
    g->stream_ms = 50u;
    srv_node_win_rate(&g->c, 1u);
    run(g, 300u);
    frame(g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
}

static void up(rig_t *g)
{
    up_at(g, 1000u);
}

/* @p ms with a frame every 100ms, the rail still on. */
static void rail_on(rig_t *g, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g->now % 100u == 0u) {
            frame(g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
        }
        run(g, 1u);
    }
}

/* The rail's OFF asked and sent now, answered with @p st from here on. */
static void rail_off(rig_t *g, uint16_t st)
{
    g->off_st = st;
    CHECK(srv_node_rail(&g->c, false));
    step(g);
}

/* The panel acts on the error: every output off, its STOP latched. */
static void panel_stops(rig_t *g)
{
    g->stopped = true;
    ++g->stop_seq;
}

TEST_CASE(an_off_that_never_passes_is_one_error_at_1000ms)
{
    for (size_t i = 0; i < sizeof k_passing / sizeof k_passing[0]; ++i) {
        static rig_t g;
        up(&g);
        rail_off(&g, k_passing[i]);
        rail_on(&g, 999u);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        rail_on(&g, 1u);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.offs_late, 1u);
        CHECK_EQ(g.c.off_err, RCNODE_SPT_RAIL);
        CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
        CHECK_EQ(g.c.safes, 1u);            /* the controller's own SAFE */
        srv_view_t v;
        srv_node_view(&g.c, g.now, &v);
        CHECK_EQ(v.off_late, RCNODE_SPT_RAIL);
        /* It goes on every 20ms, and counts no more. */
        panel_stops(&g);
        const unsigned tries = g.off_tries;
        rail_on(&g, 5000u);
        CHECK(g.off_tries - tries >= 200u);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.offs_no, 0u);
    }
}

TEST_CASE(an_off_taken_at_900ms_is_none)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 880u);
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 20u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
    rail_on(&g, 3000u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
}

TEST_CASE(an_off_taken_at_1500ms_is_one_that_clears_and_the_next_counts_again)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 1000u);
    panel_stops(&g);
    rail_on(&g, 480u);
    CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 20u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    g.stopped = false;                      /* the operator's reset */
    rail_on(&g, 2000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_safe(&g.c));
    rail_on(&g, 50u);
    /* A new OFF has its own 1000ms and its own error. */
    rail_off(&g, 0x10Eu);
    rail_on(&g, 999u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 2u);
    CHECK_EQ(g.c.offs_late, 2u);
}

/* The node answers no write at all: the write's own 1000ms are the OFF's. */
TEST_CASE(an_off_without_an_answer_is_one_error_too)
{
    static rig_t g;
    up(&g);
    run(&g, 5u);
    g.wr_delay = 100000u;
    CHECK(srv_node_port(&g.c, 3u, false));
    step(&g);
    CHECK(g.wr_held);
    rail_on(&g, 999u);
    CHECK_EQ(g.c.offs_late, 0u);
    rail_on(&g, 1u);
    CHECK_EQ(g.c.offs_late, 1u);
    CHECK_EQ(g.c.off_err, 0x0008u);
}

TEST_CASE(a_refusal_for_good_keeps_its_own_error_and_ends_the_off)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x113u);
    CHECK_EQ(g.off_tries, 1u);
    rail_on(&g, 3000u);
    CHECK_EQ(g.off_tries, 1u);              /* goes no more */
    CHECK_EQ(g.c.offs_no, 1u);
    CHECK_EQ(g.c.offs_late, 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
}

/* Refused once it is late: the same OFF, so no second error, and it goes on
 * until the node takes it. */
TEST_CASE(a_late_off_the_node_then_refuses_goes_on_without_a_second_error)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 1100u);
    g.off_st = 0x113u;
    const unsigned tries = g.off_tries;
    rail_on(&g, 1000u);
    CHECK(g.off_tries - tries >= 40u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
    g.off_st = 0u;
    rail_on(&g, 25u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
}

TEST_CASE(a_stop_during_the_retry_goes_first_and_leaves_the_off_its_time)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 500u);
    clear_writes(&g);
    panel_stops(&g);
    rail_on(&g, 5u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
    const unsigned tries = g.off_tries;
    rail_on(&g, 494u);
    CHECK(g.off_tries - tries >= 20u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.offs_late, 1u);
}

TEST_CASE(the_1000ms_run_across_the_clocks_wrap)
{
    static rig_t g;
    up_at(&g, UINT32_MAX - 700u);           /* the OFF 400ms before it */
    rail_off(&g, 0x10Eu);
    CHECK(g.now > UINT32_MAX - 500u);
    rail_on(&g, 999u);
    CHECK(g.now < 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    /* Asked at the clock's 0. */
    static rig_t z;
    up_at(&z, UINT32_MAX - 299u);
    CHECK_EQ(z.now, 0u);
    rail_off(&z, 6u);
    rail_on(&z, 999u);
    CHECK_EQ(srv_node_errors(&z.c), 0u);
    rail_on(&z, 1u);
    CHECK_EQ(srv_node_errors(&z.c), 1u);
}

/* Each OFF has its own time; one that turns late while another is late adds
 * no error, and the refusals stand until both are taken. */
TEST_CASE(each_off_has_its_own_1000ms_and_late_ones_share_an_error)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 900u);
    g.off_st = 0u;
    rail_on(&g, 25u);                       /* the rail's is taken */
    g.off_st = 0x10Eu;
    CHECK(srv_node_port(&g.c, 2u, false));
    step(&g);
    rail_on(&g, 500u);
    CHECK(srv_node_source(&g.c, 0x0030u, RCNODE_SSRC_OFF));
    step(&g);
    rail_on(&g, 499u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.off_err, 0x0004u);
    rail_on(&g, 499u);
    CHECK_EQ(srv_node_off_late(&g.c), 0x0004u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0x0034u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    g.off_st = 0u;
    rail_on(&g, 50u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
}

/* An OFF asked again while the first is in flight: the node's answer ends
 * the first, late or not, and the second counts from then. */
TEST_CASE(an_off_asked_again_in_flight_counts_from_the_answer)
{
    for (unsigned late = 0; late < 2u; ++late) {
        static rig_t g;
        up(&g);
        rail_off(&g, 0x10Eu);
        rail_on(&g, late != 0u ? 1100u : 500u);
        /* The next OFF stays without an answer for now. */
        while (g.c.wr_op != RCNODE_OP_SRV_POWER) {
            g.wr_delay = !g.c.off_wait || g.now - g.c.off_ms == SRV_OFF_RETRY_MS - 1u
                             ? 100000u : 0u;
            rail_on(&g, 1u);
        }
        CHECK(g.wr_held);
        rail_on(&g, 300u);
        CHECK(srv_node_rail(&g.c, false));
        CHECK_EQ(srv_node_errors(&g.c), late);
        bleu_evt_t e = ev(BLEU_EV_WRITE_DONE, g.wr_act.token);
        feed(&g, &e);                       /* taken */
        g.wr_held = false;
        g.wr_delay = 0u;                    /* the second fails from here */
        step(&g);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        rail_on(&g, 999u);
        CHECK_EQ(srv_node_errors(&g.c), late);
        rail_on(&g, 1u);
        CHECK_EQ(srv_node_errors(&g.c), late + 1u);
    }
}

TEST_CASE(nothing_drives_while_an_off_is_late)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 990u);
    /* Asked in time, they wait behind the OFF: the error drops them. */
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_port(&g.c, 1u, true));
    rail_on(&g, 10u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK(!g.c.arm_due);
    CHECK_EQ(g.c.port_on_due, 0u);
    /* The STOP reset or not, none is taken now, and the panel's own ACCEPT
     * is not asked. */
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OFF_LATE);
    CHECK_EQ(g.c.arm_why, SRV_ARM_OFF_LATE);
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_OFF_LATE);
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ARM, SRV_ARM_ALL, g.now),
             SRV_ARM_OFF_LATE);
    CHECK(!srv_node_rail(&g.c, true));
    CHECK(!srv_node_port(&g.c, 1u, true));
    CHECK(srv_node_port(&g.c, 1u, false));  /* an OFF always */
    CHECK(srv_node_source(&g.c, 0x0001u, RCNODE_SSRC_PASS));
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.up && n.off_late);
    n.accepted = false;
    n.bonded = true;
    const pair_local_t safe = { false, false, false, 0u };
    CHECK(!srv_accept_due(&n, &safe, true));
    n.off_late = false;
    CHECK(srv_accept_due(&n, &safe, true));
    /* Taken: the ONs dropped do not come back. */
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 200u);
    for (unsigned i = 0; i < g.nw; ++i) {
        CHECK(g.w[i].op != RCNODE_OP_SRV_ARM);
        CHECK(g.w[i].op != RCNODE_OP_SRV_POWER || g.w[i].pw_on == 0u);
    }
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_rail(&g.c, true));
}

/* A source tap drops the OFF owed to its channel: not a late one. */
TEST_CASE(a_late_source_off_is_not_replaced)
{
    static rig_t g;
    up(&g);
    g.off_st = 0x10Eu;
    CHECK(srv_node_source(&g.c, 0x0003u, RCNODE_SSRC_OFF));
    step(&g);
    rail_on(&g, 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.off_err, 0x0003u);
    CHECK(!srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_BENCH));
    CHECK(srv_node_source(&g.c, 0x0004u, RCNODE_SSRC_BENCH));
    CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_OFF));
    CHECK_EQ(srv_node_off_late(&g.c), 0x0003u);
}

/* The link's end in the 1000ms: the lost node's own error, not this one, and
 * nothing of the OFF on the next link. */
TEST_CASE(a_link_lost_meanwhile_is_the_lost_nodes_error_alone)
{
    for (int late = 0; late < 2; ++late) {
        static rig_t g;
        up(&g);
        rail_off(&g, 0x10Eu);
        rail_on(&g, late != 0 ? 1200u : 600u);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 1u : 0u);
        bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
        e.status = 0x208u;                  /* the supervision timeout */
        feed(&g, &e);
        step(&g);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 2u : 1u);
        CHECK_EQ(g.c.offs_late, late != 0 ? 1u : 0u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        run(&g, 5000u);
        CHECK(g.c.linked);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 2u : 1u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
    }
}

TEST_CASE(the_bench_refuses_every_arm_and_names_the_off)
{
    static bench_pair_t p;
    static const pair_local_t local = { false, false, false, 0u };
    static const pair_need_t node_run = { .node_roles = LINK_ARM_ALL };
    static const pair_need_t local_run = { .local_roles = 1u };
    pair_node_t n;
    memset(&n, 0, sizeof n);
    n.off_late = true;                      /* linked or its frames stale */
    pair_act_t act;
    bench_pair_init(&p);
    CHECK_EQ(bench_pair_ready(&node_run, &local, &n), PAIR_OFF_LATE);
    CHECK_EQ(bench_pair_arm(&p, &node_run, &local, &n, 0u, &act), PAIR_OFF_LATE);
    CHECK(act.refused && !act.srv_arm && !act.local_arm);
    CHECK_EQ(bench_pair_arm(&p, &local_run, &local, &n, 0u, &act), PAIR_OFF_LATE);
    CHECK(act.refused && !act.local_arm);
    CHECK_EQ(bench_pair_accept(&p, &local, &n, 0u, &act), PAIR_OFF_LATE);
    CHECK(act.refused && !act.srv_accept);
    CHECK_EQ(srv_pair_why_text(PAIR_OFF_LATE), TX_SNODE_ARM_OFF_LATE);
    n.off_late = false;
    CHECK_EQ(bench_pair_arm(&p, &local_run, &local, &n, 0u, &act), PAIR_OK);
}

/* The band's cells of a UTF-8 line. */
static size_t cells(const char *s)
{
    size_t n = 0u;
    for (; *s != '\0'; ++s) {
        n += ((unsigned char)*s & 0xC0u) != 0x80u ? 1u : 0u;
    }
    return n;
}

TEST_CASE(the_alert_names_the_output_and_what_to_do)
{
    static const struct { uint16_t what; const char *name; } k[] = {
        { 0x0001u, " S1 " }, { 0x0100u, " S9 " }, { 0x0003u, " S1 S2 " },
        { 0x0007u, " S1-S3 " }, { 0x01FFu, " S1-S9 " }, { 0x0039u, " S1 S4-S6 " },
        { 0x01DBu, " S1 S2 S4 S5 S7-S9 " },
    };
    const ui_lang_t was = ui_text_language();
    char line[SRV_OFF_LATE_LINE];
    for (int de = 0; de < 2; ++de) {
        ui_text_set_language(de != 0 ? UI_LANG_DE : UI_LANG_EN);
        const char *pull = de != 0 ? "VERSORGUNG DES MODULS TRENNEN"
                                   : "PULL THE NODE'S SUPPLY";
        for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
            srv_off_late_line(line, sizeof line, k[i].what);
            CHECK(strstr(line, k[i].name) != NULL);
            CHECK(strstr(line, pull) != NULL);
        }
        for (uint32_t m = 1u; m <= RCNODE_SPT_PORTS; ++m) {
            srv_off_late_line(line, sizeof line, (uint16_t)m);
            CHECK(cells(line) <= 94u);
        }
        srv_off_late_line(line, sizeof line, RCNODE_SPT_RAIL | 0x0003u);
        CHECK_STR_EQ(line, ui_tr(TX_ALERT_SRV_OFF_LATE_RAIL));
        CHECK(strstr(line, pull) != NULL);
    }
    ui_text_set_language(was);
    srv_off_late_line(NULL, 5u, 1u);
    line[0] = 'x';
    srv_off_late_line(line, 0u, 1u);
    CHECK_EQ(line[0], 'x');
    CHECK_EQ(srv_node_off_late(NULL), 0u);
}

int main(void)
{
    RUN(an_off_that_never_passes_is_one_error_at_1000ms);
    RUN(an_off_taken_at_900ms_is_none);
    RUN(an_off_taken_at_1500ms_is_one_that_clears_and_the_next_counts_again);
    RUN(an_off_without_an_answer_is_one_error_too);
    RUN(a_refusal_for_good_keeps_its_own_error_and_ends_the_off);
    RUN(a_late_off_the_node_then_refuses_goes_on_without_a_second_error);
    RUN(a_stop_during_the_retry_goes_first_and_leaves_the_off_its_time);
    RUN(the_1000ms_run_across_the_clocks_wrap);
    RUN(each_off_has_its_own_1000ms_and_late_ones_share_an_error);
    RUN(an_off_asked_again_in_flight_counts_from_the_answer);
    RUN(nothing_drives_while_an_off_is_late);
    RUN(a_late_source_off_is_not_replaced);
    RUN(a_link_lost_meanwhile_is_the_lost_nodes_error_alone);
    RUN(the_bench_refuses_every_arm_and_names_the_off);
    RUN(the_alert_names_the_output_and_what_to_do);
    return test_summary("srv_node_off");
}
