/**
 * @file test_plane_batch_hitec.c
 * @brief A batch of LIMIT RUN, SEARCH+PROG, over a classic Hitec servo, on
 *        the Hitec bench (hitec_limit_panel_rig.h) by the PLANE screen's own
 *        controls.
 *
 * The failures this is about: a Hitec servo that is run with pulses it does
 * not fit into, one that is written by another maker's programmer, and an
 * output left on after its run.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_limit_panel_rig.h"

/* The Hitec rig's flag has the card's name. */
#define g_card g_plane_card
#include "plane_card_rig.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "plane_screen.h"

/* What the card reads beside the bench. */
static void each_ms(void)
{
    if (g_ms % 20u == 0u) {
        pcard_frame();
    }
}

/* The finger on a control, and off it. */
static void part(plane_ctl_id_t id, int arg, touch_event_type_t t)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    CHECK(!gfx_rect_empty(r));
    ev(r.x + r.w / 2, r.y + r.h / 2, t, 1);
}

static void tap_on(plane_ctl_id_t id, int arg)
{
    part(id, arg, TOUCH_EVENT_DOWN);
    part(id, arg, TOUCH_EVENT_UP);
    hl_ms(300u);
}

/* The hold of the step, begun as soon as it is ready, 10s at most. */
static bool hold(void)
{
    for (int i = 0; i < 100 && !pb_ready(); ++i) {
        hl_ms(100u);
    }
    if (!pb_ready()) {
        for (unsigned i = 0u; i < pb.rows; ++i) {
            if (pb.row[i].bad) {
                printf("refused: %s: %s\n", pb.row[i].label, pb.row[i].why);
            }
        }
        return false;
    }
    part(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    hl_ms(2100u);
    return pb_driven();
}

static void to_end(void)
{
    for (int i = 0; i < 6000 && pb_driven(); ++i) {
        hl_ms(100u);
    }
    CHECK(!pb_driven());
}

/* One servo on the table at the rig's port, its label as given, and a new
 * batch with these pulses up to CENTER. */
static void batch(const char *id, uint8_t pulses)
{
    static plane_t p;
    hl_fresh(true);
    servo_hs5645();
    g_drv.d_silent = true;
    servo_screen_set_armed(false);
    disarm();
    hl_ms(200u);
    scr->leave();
    hl_ms(200u);
    pcard_fresh();
    CHECK_EQ(plane_init(&p, PLANE_SERVOS), PLANE_OK);
    plane_key_t keys[PLANE_SHOWN_MAX];
    CHECK(plane_list(&p, keys) > 0u);
    CHECK_EQ(plane_set_servo(&p, keys[0], id, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&p, keys[0], 1u + CH, NULL), PLANE_OK);
    pcard_plane("Table", &p);
    ui_router_goto(SCREEN_PLANE);
    scr = plane_screen();
    scr->reset();
    scr->enter();
    hl.each_ms = each_ms;
    hl.rail_is_pd = true;
    hl_ms(400u);
    tap_on(PLANE_C_ROW, 0);
    tap_on(PLANE_C_BATCH, 0);
    tap_on(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
    tap_on(PLANE_C_WRITES, 1);
    tap_on(PLANE_C_PULSES, pulses);
    tap_on(PLANE_C_START, 0);
    hl_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
}

/* Off the screen, as other suites take the bench. */
static void done(void)
{
    scr->leave();
    hl_ms(2000u);
    hl.each_ms = NULL;
    CHECK(!hl.armed);
    scr = servo_fn_screen(SERVO_FN_LIVE);
}

TEST_CASE(a_classic_servo_is_programmed_with_the_wide_pulses)
{
    batch("HITEC-00001", PLANE_PULSES_WIDE);
    CHECK(hold());
    to_end();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(hold());
    to_end();
    CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK(!hl.armed);
    const plane_row_t *r = pb_row_now();
    CHECK_EQ(r->ident.family, SERVO_LIMRUN_FAM_HITEC_C);
    CHECK_STR_EQ(r->ident.model, "HS-5645MG");
    CHECK(r->ends);
    CHECK(g_drv.eeprom[0x14] < 162u || g_drv.eeprom[0x13] < 194u);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
    done();
}

/* Its range lies outside 1000 to 2000us: READY says so, and no GO. */
TEST_CASE(the_standard_pulses_hold_a_hitec_servo_back_with_a_reason)
{
    batch("HITEC-00001", PLANE_PULSES_STANDARD);
    CHECK(hold());
    to_end();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    const uint8_t was[2] = { g_drv.eeprom[0x13], g_drv.eeprom[0x14] };
    CHECK(!hold());
    bool said = false;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        said = said || (pb.row[i].bad && pb.row[i].why[0] != '\0');
    }
    CHECK(said);
    hl_ms(2000u);
    CHECK(!hl.armed);
    CHECK_EQ(g_drv.eeprom[0x13], was[0]);
    CHECK_EQ(g_drv.eeprom[0x14], was[1]);
    done();
}

int main(void)
{
    RUN(a_classic_servo_is_programmed_with_the_wide_pulses);
    RUN(the_standard_pulses_hold_a_hitec_servo_back_with_a_reason);
    return test_summary("plane_batch_hitec");
}
