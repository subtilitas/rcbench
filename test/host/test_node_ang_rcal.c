/**
 * @file
 * @brief The angle node's remote CALIBRATE
 *         (firmware/node/main/sensor/node_ang_rcal.c).
 *
 * The failures this is about: a central that calibrates a node while its
 * screen or console gathers too, a face taken from a moving node, from no
 * samples or during the warm-up, a FACE or SOLVE without a session that
 * changes the calibration, a session that outlives the link and holds
 * the gathering, and a report whose bytes say otherwise than the node.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_ang_rcal.h"

#include <math.h>
#include <string.h>

/** @brief The gravity of each face in the node frame, 1g. */
static const float k_up[RCNODE_FACES][3] = {
    { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f },
};

/**
 * @brief Samples of a still board, 5 every 20ms, with the session's step
 *        after each batch, until the face is taken or @p ms passed.
 * @return the time at the end, ms
 */
static uint32_t hold(nrc_t *r, nang_cal_t *k, uint8_t face, uint32_t t,
                     uint32_t ms, float scale)
{
    const uint32_t end = t + ms;
    while (t < end) {
        for (unsigned i = 0u; i < 5u; ++i) {
            float g[3];
            for (unsigned a = 0u; a < 3u; ++a) {
                g[a] = k_up[face][a] * scale;
            }
            nang_cal_add(k, g, t);
        }
        (void)nrc_step(r, k, t, false);
        if (r->state == RCNODE_ACS_TAKEN) {
            break;
        }
        t += 20u;
    }
    return t;
}

static const nrc_node_t k_node = { RCNODE_AXIS_Y, 45u, 120u, true, false };

TEST_CASE(a_session_takes_six_faces_and_solves)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    CHECK_EQ(nrc_start(&r, &k, false), RCNODE_ACW_NONE);
    CHECK_EQ(r.state, RCNODE_ACS_READY);
    uint32_t t = 1000u;
    for (uint8_t f = 0u; f < RCNODE_FACES; ++f) {
        CHECK_EQ(nrc_face(&r, &k, f, t, false, true), RCNODE_ACW_NONE);
        CHECK_EQ(r.state, RCNODE_ACS_GATHER);
        rcnode_ang_set_t p;
        nrc_report(&r, &k, &k_node, t + 1000u, &p);
        t = hold(&r, &k, f, t, 3000u, 1.02f);
        CHECK_EQ(r.state, RCNODE_ACS_TAKEN);
        CHECK_EQ(r.face, f);
        CHECK_EQ(r.dg[f], 20);           /* 1.02g as taken */
        CHECK((k.have & (1u << f)) != 0u);
        t += 100u;
    }
    acc_cal_t c;
    CHECK_EQ(nrc_solve(&r, &k, &c), ACC_CAL_OK);
    CHECK_EQ(r.state, RCNODE_ACS_SOLVED);
    for (unsigned f = 0u; f < RCNODE_FACES; ++f) {
        CHECK(r.dg[f] >= -1 && r.dg[f] <= 1);   /* calibrated: 1.00g */
    }
    nrc_saved(&r, true);
    rcnode_ang_set_t p;
    nrc_report(&r, &k, &k_node, t, &p);
    CHECK_EQ(p.state, RCNODE_ACS_SOLVED);
    CHECK_EQ(p.have, 0x3Fu);
    CHECK_EQ(p.flags, RCNODE_ASF_SAVED | RCNODE_ASF_CAL | RCNODE_ASF_SESSION);
    CHECK_EQ(p.axis, RCNODE_AXIS_Y);
    CHECK_EQ(p.arc_deg, 45u);
    CHECK_EQ(p.len_mm, 120u);
    CHECK_EQ(p.bad, 0xFFu);
    uint8_t b[RCNODE_ANG_SET_LEN];
    CHECK_EQ(rcnode_enc_ang_set(&p, b, sizeof b), (size_t)RCNODE_ANG_SET_LEN);
    nrc_cancel(&r, &k);
    CHECK(!r.active);
    CHECK_EQ(r.state, RCNODE_ACS_IDLE);
}

TEST_CASE(the_report_runs_held_and_spread_while_a_face_gathers)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    (void)nrc_face(&r, &k, RCNODE_FACE_ZN, 0u, false, true);
    (void)hold(&r, &k, RCNODE_FACE_ZN, 0u, 1000u, 1.0f);
    rcnode_ang_set_t p;
    nrc_report(&r, &k, &k_node, 1000u, &p);
    CHECK_EQ(p.state, RCNODE_ACS_GATHER);
    CHECK_EQ(p.face, RCNODE_FACE_ZN);
    CHECK(p.held_ms >= 980u && p.held_ms <= 1000u);
    CHECK_EQ(p.spread_mg, 0u);
    CHECK_EQ(p.dg[RCNODE_FACE_ZN], RCNODE_DG_NONE);
}

/* The frames carry UNCAL while the axis cannot be read (nang_cal_holds()): the
 * report says the same, and never an axis no reader knows. */
TEST_CASE(the_report_names_no_calibration_without_an_axis)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    nrc_node_t nd = k_node;
    rcnode_ang_set_t p;
    nd.cal = true;
    nrc_report(&r, &k, &nd, 0u, &p);
    CHECK_EQ(p.flags & RCNODE_ASF_CAL, RCNODE_ASF_CAL);
    nd.axis = NANG_AXIS_UNREAD;
    nrc_report(&r, &k, &nd, 0u, &p);
    CHECK_EQ(p.flags & RCNODE_ASF_CAL, 0u);
    CHECK_EQ(p.axis, RCNODE_AXIS_X);
    uint8_t b[RCNODE_ANG_SET_LEN];
    CHECK_EQ(rcnode_enc_ang_set(&p, b, sizeof b), (size_t)RCNODE_ANG_SET_LEN);
}

TEST_CASE(a_move_no_samples_and_the_warm_up_begin_the_face_again)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    (void)nrc_face(&r, &k, RCNODE_FACE_XP, 0u, false, true);
    uint32_t t = hold(&r, &k, RCNODE_FACE_XP, 0u, 500u, 1.0f);
    /* A knock: the board 30mg off for 100ms. */
    bool moved = false;
    for (unsigned f = 0u; f < 5u && !moved; ++f) {
        t += 20u;
        for (unsigned i = 0u; i < 5u; ++i) {
            const float g[3] = { 1.03f, 0.0f, 0.0f };
            nang_cal_add(&k, g, t);
        }
        moved = nrc_step(&r, &k, t, false) && r.why == RCNODE_ACW_MOVED;
    }
    CHECK(moved);
    CHECK(r.why_mg >= 8u);
    t = hold(&r, &k, RCNODE_FACE_XP, t, 200u, 1.0f);
    CHECK_EQ(r.state, RCNODE_ACS_GATHER);
    /* No sample for 200ms. */
    t += 200u;
    CHECK(nrc_step(&r, &k, t, false));
    CHECK_EQ(r.why, RCNODE_ACW_NO_SAMPLES);
    /* The warm-up: begun again, the reason kept. */
    t = hold(&r, &k, RCNODE_FACE_XP, t, 1000u, 1.0f);
    CHECK(nrc_step(&r, &k, t, true));
    CHECK_EQ(r.why, RCNODE_ACW_WARMING);
    CHECK_EQ(r.state, RCNODE_ACS_GATHER);
    rcnode_ang_set_t p;
    nrc_report(&r, &k, &k_node, t, &p);
    CHECK(p.held_ms == 0u);
    /* Still again: taken 2s on. */
    (void)hold(&r, &k, RCNODE_FACE_XP, t + 20u, 3000u, 1.0f);
    CHECK_EQ(r.state, RCNODE_ACS_TAKEN);
    CHECK_EQ(r.why, RCNODE_ACW_NONE);
}

TEST_CASE(a_moved_face_names_its_spread)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    (void)nrc_face(&r, &k, RCNODE_FACE_YP, 0u, false, true);
    uint32_t t = 0u;
    bool moved = false;
    for (unsigned f = 0u; f < 60u && !moved; ++f, t += 20u) {
        const float wob = (f / 2u) % 2u == 0u ? 0.0f : 0.02f;
        for (unsigned i = 0u; i < 5u; ++i) {
            const float g[3] = { wob, 1.0f, 0.0f };
            nang_cal_add(&k, g, t);
        }
        (void)nrc_step(&r, &k, t, false);
        moved = r.why == RCNODE_ACW_MOVED;
    }
    CHECK(moved);
    CHECK(r.why_mg >= 8u);
    CHECK_EQ(r.state, RCNODE_ACS_GATHER);
}

TEST_CASE(commands_are_refused_with_their_reason)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    acc_cal_t c;
    CHECK_EQ(nrc_face(&r, &k, 0u, 0u, false, true), RCNODE_ACW_NO_SESSION);
    CHECK_EQ(nrc_solve(&r, &k, &c), ACC_CAL_E_ARG);
    CHECK_EQ(r.why, RCNODE_ACW_NO_SESSION);
    CHECK_EQ(r.state, RCNODE_ACS_IDLE);
    CHECK(!nrc_step(&r, &k, 0u, false));
    /* The screen or the console gathers: START refused, its face kept. */
    (void)nang_cal_begin(&k, 2, 0u);
    CHECK_EQ(nrc_start(&r, &k, true), RCNODE_ACW_BUSY);
    CHECK(!r.active);
    CHECK_EQ(k.face, 2);
    nrc_cancel(&r, &k);                 /* no session: the face stays */
    CHECK_EQ(k.face, 2);
    CHECK_EQ(nrc_start(&r, &k, false), RCNODE_ACW_NONE);
    CHECK_EQ(nrc_face(&r, &k, 0u, 0u, true, true), RCNODE_ACW_WARMING);
    CHECK_EQ(r.state, RCNODE_ACS_READY);
    CHECK_EQ(nrc_face(&r, &k, 0u, 0u, false, false), RCNODE_ACW_NO_SENSOR);
    CHECK_EQ(nrc_face(&r, &k, 6u, 0u, false, true), RCNODE_ACW_NO_SESSION);
    /* SOLVE with faces missing: refused, the first missing named. */
    CHECK_EQ(nrc_solve(&r, &k, &c), ACC_CAL_E_ARG);
    CHECK_EQ(r.state, RCNODE_ACS_REFUSED);
    CHECK_EQ(r.bad, 0u);
    CHECK_EQ(r.result, (uint8_t)ACC_CAL_E_ARG);
}

TEST_CASE(cancel_mid_face_drops_it_and_keeps_the_calibration)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    uint32_t t = 0u;
    (void)nrc_face(&r, &k, 4u, t, false, true);
    t = hold(&r, &k, 4u, t, 3000u, 1.0f);
    (void)nrc_face(&r, &k, 5u, t, false, true);
    t = hold(&r, &k, 5u, t, 1000u, 1.0f);   /* half a face */
    CHECK_EQ(k.face, 5);
    nrc_cancel(&r, &k);
    CHECK_EQ(k.face, -1);
    CHECK(!r.active);
    rcnode_ang_set_t p;
    nrc_report(&r, &k, &k_node, t, &p);
    CHECK_EQ(p.state, RCNODE_ACS_IDLE);
    CHECK_EQ(p.have, 0u);
    CHECK_EQ(p.face, 0xFFu);
    CHECK_EQ(p.flags & RCNODE_ASF_SESSION, 0u);
    /* A new START forgets the faces before. */
    (void)nrc_start(&r, &k, false);
    CHECK_EQ(k.have, 0u);
    /* A face gathered again loses its taken bit until it is taken. */
    (void)nrc_face(&r, &k, 4u, t, false, true);
    t = hold(&r, &k, 4u, t, 3000u, 1.0f);
    CHECK((k.have & 0x10u) != 0u);
    (void)nrc_face(&r, &k, 4u, t, false, true);
    CHECK_EQ(k.have & 0x10u, 0u);
}

TEST_CASE(dg_is_held_to_a_byte)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    (void)nrc_face(&r, &k, 0u, 0u, false, true);
    (void)hold(&r, &k, 0u, 0u, 3000u, 1.3f);
    CHECK_EQ(r.dg[0], 127);
    (void)nrc_face(&r, &k, 1u, 3000u, false, true);
    (void)hold(&r, &k, 1u, 3000u, 3000u, 0.7f);
    CHECK_EQ(r.dg[1], -127);
}

/* Samples stop for 120ms and come back before a step: nang_cal_add()
 * begins the face again, and the session names NO SAMPLES all the same. */
TEST_CASE(a_gap_found_by_the_samples_is_named)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    (void)nrc_start(&r, &k, false);
    (void)nrc_face(&r, &k, 0u, 0u, false, true);
    const float g[3] = { 1.0f, 0.0f, 0.0f };
    nang_cal_add(&k, g, 0u);
    for (uint32_t t = 20u; t <= 100u; t += 20u) {
        CHECK(!nrc_step(&r, &k, t, false));
    }
    nang_cal_add(&k, g, 120u);           /* the gap: begun again here */
    CHECK(nrc_step(&r, &k, 120u, false));
    CHECK_EQ(r.why, RCNODE_ACW_NO_SAMPLES);
    CHECK_EQ(r.state, RCNODE_ACS_GATHER);
    /* The screen's CALIBRATE reads the same reason (nang_cal_why()). */
    CHECK_EQ(nang_cal_why(&k, 120u, NULL), NANG_FACE_GAP);
    /* No new begin-again: the reason stays, nothing changes. */
    nang_cal_add(&k, g, 140u);
    CHECK(!nrc_step(&r, &k, 140u, false));
    CHECK_EQ(r.why, RCNODE_ACW_NO_SAMPLES);
}

/* The node task applies a START its queue held when the link ended, then
 * the link's end queued behind it (node_link_end_post()): the session ends
 * and the screen's CALIBRATE may gather again. */
TEST_CASE(a_start_queued_before_the_links_end_is_ended_by_it)
{
    nrc_t r;
    nang_cal_t k;
    nrc_init(&r);
    nang_cal_init(&k);
    CHECK_EQ(nrc_start(&r, &k, false), RCNODE_ACW_NONE);    /* queued */
    CHECK_EQ(nrc_face(&r, &k, 3u, 0u, false, true), RCNODE_ACW_NONE);
    nrc_cancel(&r, &k);                                      /* link end */
    CHECK(!r.active);
    CHECK_EQ(k.face, -1);
    CHECK(nang_cal_begin(&k, 0, 0u));   /* the screen's step 1 */
}

int main(void)
{
    RUN(a_session_takes_six_faces_and_solves);
    RUN(the_report_runs_held_and_spread_while_a_face_gathers);
    RUN(the_report_names_no_calibration_without_an_axis);
    RUN(a_move_no_samples_and_the_warm_up_begin_the_face_again);
    RUN(a_moved_face_names_its_spread);
    RUN(commands_are_refused_with_their_reason);
    RUN(cancel_mid_face_drops_it_and_keeps_the_calibration);
    RUN(dg_is_held_to_a_byte);
    RUN(a_gap_found_by_the_samples_is_named);
    RUN(a_start_queued_before_the_links_end_is_ended_by_it);
    return test_summary("node_ang_rcal");
}
