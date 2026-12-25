/*
 * The supplies of the RECEIVER screen (analyser_supply.c) on the real screen
 * under the router, against a PD mini that takes a command one or more
 * frames after it is asked, and the IOmcu's pass-through and output bank
 * (rx_pass_rig.h).
 *
 * Under test: the 2s hold that switches the servo supply on and the press
 * that switches it off; whose output it is, and that leaving RECEIVER
 * switches off what RECEIVER switched on and nothing else, whatever becomes
 * of the ON and whenever the leave comes; what ends a hold; what the box
 * says for each board, supply and pass-through, in both languages; the run
 * from the supply to a driven pulse and back.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "rx_pass_rig.h"

#include "analyser_map_int.h"
#include "analyser_pass.h"
#include "analyser_screen.h"
#include "instruments_spots.h"
#include "outputs_screen.h"
#include "rx_pick.h"
#include "analyser_supply_int.h"
#include "prog5v_box.h"
#include "prog_supply_link.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_footer.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;

/* The PD mini and the way to it, as the control task has them. */
static struct {
    bool     on;        /* its output                                    */
    int      coming;    /* frames until an ON taken is applied, or -1    */
    int      delay;     /* the frames an ON takes                        */
    bool     lose;      /* the next ON never lands                       */
    bool     online;    /* it answers                                    */
    unsigned ons;       /* ONs taken                                     */
    unsigned offs;      /* OFFs taken                                    */
} pd;

static uint16_t g_rc[16];       /* the receiver's channels, us            */
static bool     g_enabled;      /* the pass-through is on                 */

static bool     g_asked;        /* its ON is asked, not yet in force      */
static bool     g_leaving;      /* its OFF is asked, not yet in force     */

/* What the control task sends the screens. */
static void publish(void)
{
    supply_state_t st;
    rx_pass_feed_t f;
    ui_bench_status_t b = *ui_router_status();

    memset(&st, 0, sizeof(st));
    st.online = pd.online;
    st.output = pd.on;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.v = pd.on ? 6.01f : 0.0f;
    st.i = pd.on ? 0.12f : 0.0f;
    st.p = st.v * st.i;
    supply_screen_set_output(pd.on);
    supply_screen_push(&st);
    supply_screen_set_on_coming(pd.on || pd.coming >= 0);

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = g_enabled && !g_asked;
    f.want_on = g_enabled && !g_leaving;
    f.state = (uint8_t)rx_pass_state(&g_p);
    f.armed = outputs_armed_roles(&g_o) != 0u;
    f.armed_own = f.armed;
    rxp_ui_feed(&f);

    b.link_up = true;
    b.armed = f.armed;
    ui_router_set_status(&b);
}

/* One frame of 20ms: the screen's tick, its commands, the bench. */
static void frame(void)
{
    supply_cmd_t c;
    servo_cmd_t sv;

    ui_router_tick(0.02f);
    while (servo_screen_rx_take(&sv)) {
        if (sv.kind == SERVO_CMD_ARM) {
            arm();
        } else {
            outputs_arm_roles(&g_o, 0u, g_ms);
        }
    }
    if (ui_router_take_stop()) {
        supply_screen_cancel_on();
        pd.on = false;
        pd.coming = -1;
        outputs_arm_roles(&g_o, 0u, g_ms);
    }
    if (pd.coming >= 0 && pd.coming-- == 0) {
        pd.on = true;
    }
    if (supply_screen_poll_cmd(&c)) {
        if (c.off) {
            ++pd.offs;
            pd.on = false;
            pd.coming = -1;
        } else if (c.on) {
            ++pd.ons;
            if (!pd.lose) {
                pd.coming = pd.delay;
            }
            pd.lose = false;
        }
    }
    if (g_enabled) {
        sbus_frame(g_rc, false, false);
        sbus_frame(g_rc, false, false);
        tick(6u);
    } else {
        tick(20u);
    }
    publish();
}

static void frames(unsigned n)
{
    while (n-- > 0u) {
        frame();
    }
}

/* RECEIVER on top on a SAFE bench, a PD mini answering at 6.00V and 2.00A,
 * its output off; @p carrier: the rbmod carrier, PROG 5V read off. */
static void start(bool carrier)
{
    fresh();
    all_us(g_rc, 1500u);
    g_enabled = false;
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    ui_router_init();
    prog5v_box_reset();
    if (carrier) {
        prog5v_box_publish((uint8_t)PROG_SUPPLY_OFF, 21u,
                           (uint8_t)PROG5V_HELD_NONE);
    }
    supply_screen()->reset();
    supply_screen_set_ports_own(carrier);
    supply_screen_set_model(false);
    supply_screen_put(6.0f, 2.0f);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    memset(&pd, 0, sizeof(pd));
    pd.online = true;
    pd.coming = -1;
    pd.delay = 1;
    publish();
    ui_router_goto(SCREEN_ANALYSER);
    frames(2u);
}

/* The pass-through on with outputs 1 to 4 mapped to channels 1 to 4, on
 * the IOmcu and in the panel's map. */
static void pass_on(void)
{
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK(rxp_map_set(k, (uint16_t)(k + 1u)));
    }
    g_enabled = true;
    frames(3u);
}

static void touch(touch_event_type_t t, int x, int y, uint8_t id)
{
    const touch_event_t e = { t, { id, (int16_t)x, (int16_t)(y + UI_BAND_H),
                                   40 }, 0u };

    ui_router_event(&e);
}

static void at_mid(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch(t, r.x + r.w / 2, r.y + r.h / 2, id);
}

static gfx_rect_t p5_button(void)
{
    return (gfx_rect_t){ ANS_ROW_X + ANS_BOX_W - PROG5V_BOX_BTN_W, ANR_P5_Y,
                         PROG5V_BOX_BTN_W, PROG5V_BOX_H };
}

/* The hold on the servo supply's ON, complete: the ON asked in the last
 * frame, not yet applied. */
static void hold_on(void)
{
    const unsigned was = pd.ons;

    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    for (int k = 0; k < 110 && pd.ons == was; ++k) {
        frame();
    }
    CHECK_EQ(pd.ons, was + 1u);
}

/* The supply on by the hold, the finger lifted. */
static void supply_on(void)
{
    hold_on();
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    frames(4u);
    CHECK(pd.on);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_RECEIVER);
}

static const char *text(int line)
{
    static char t[3][64];

    return analyser_supply_text(line, t[line], sizeof(t[line]));
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(a_2s_hold_switches_the_servo_supply_on_and_a_press_off)
{
    start(true);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    frames(95u);                                /* 1.9s */
    CHECK_EQ(pd.ons, 0u);
    CHECK(analyser_supply_held());
    frames(8u);
    CHECK_EQ(pd.ons, 1u);
    CHECK(pd.on);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_RECEIVER);
    frames(150u);                               /* the finger stays: one ON */
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    CHECK(!analyser_supply_held());
    frames(3u);
    CHECK_EQ(pd.ons, 1u);
    CHECK_EQ(pd.offs, 0u);
    /* OFF on the press, no lift. */
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    frame();
    CHECK(!pd.on);
    CHECK_EQ(pd.offs, 1u);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
    frames(150u);                               /* and is no new hold */
    CHECK_EQ(pd.ons, 1u);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
}

TEST_CASE(a_hold_let_go_or_slid_off_asks_nothing)
{
    start(true);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    frames(60u);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    CHECK(strcmp(ui_router_alert(), TR(HOLD_HINT_OUTPUT_ON)) == 0);
    frames(100u);
    CHECK_EQ(pd.ons, 0u);

    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    frames(60u);
    at_mid(TOUCH_EVENT_MOVE, analyser_supply_button(), 1u);
    CHECK(analyser_supply_held());
    touch(TOUCH_EVENT_MOVE, 100, 200, 1u);
    CHECK(!analyser_supply_held());
    at_mid(TOUCH_EVENT_MOVE, analyser_supply_button(), 1u);
    frames(100u);
    touch(TOUCH_EVENT_UP, 100, 200, 1u);
    CHECK_EQ(pd.ons, 0u);
}

/* The leave in every frame round the ON, the ON 0 to 4 frames on its way or
 * lost: the output is off within 2 frames of the leave and stays off. */
TEST_CASE(leaving_switches_off_what_receiver_switched_on_in_every_order)
{
    static const ui_screen_id_t to[] = { SCREEN_OVERVIEW, SCREEN_SUPPLY,
                                         SCREEN_SERVO };

    for (int delay = 0; delay <= 5; ++delay) {
        for (unsigned after = 0u; after <= 8u; ++after) {
            for (size_t k = 0u; k < sizeof(to) / sizeof(to[0]); ++k) {
                start(k != 1u);
                pd.delay = delay;
                pd.lose = delay == 5;
                hold_on();
                frames(after);
                ui_router_goto(to[k]);
                CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
                frames(2u);
                CHECK(!pd.on);
                for (unsigned n = 0u; n < 20u; ++n) {
                    frame();
                    CHECK(!pd.on);
                }
                CHECK_EQ(pd.ons, 1u);
            }
        }
    }
}

/* The leave in the frame of the hold's end, the ON not collected yet. */
TEST_CASE(an_on_asked_and_not_collected_goes_with_the_leave)
{
    supply_cmd_t c;

    start(true);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    for (int k = 0; k < 110 && !supply_screen_output_live(); ++k) {
        ui_router_tick(0.02f);
    }
    CHECK(supply_screen_output_live());
    ui_router_goto(SCREEN_OVERVIEW);
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.off && !c.on);
}

TEST_CASE(leaving_leaves_an_output_receiver_did_not_switch_on)
{
    static const supply_by_t by[] = { SUPPLY_BY_SUPPLY, SUPPLY_BY_SERVO,
                                      SUPPLY_BY_STICK };

    /* One nobody switched on here goes off, and the band says so. */
    start(true);
    pd.on = true;
    frames(4u);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
    ui_router_goto(SCREEN_OVERVIEW);
    frames(4u);
    CHECK(!pd.on);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(SUP_NOBODYS_OFF));
    }
    for (size_t k = 0u; k < sizeof(by) / sizeof(by[0]); ++k) {
        start(true);
        supply_screen_ask_on(by[k]);
        frames(4u);
        CHECK(pd.on);
        CHECK_EQ(supply_screen_owner(), by[k]);
        ui_router_goto(SCREEN_OVERVIEW);
        frames(4u);
        CHECK(pd.on);
        CHECK_EQ(pd.offs, 0u);
        /* Its OFF on RECEIVER acts all the same. */
        ui_router_goto(SCREEN_ANALYSER);
        frame();
        at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
        frame();
        CHECK(!pd.on);
        at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    }
}

/* A port took the supply after RECEIVER switched it on: the OFF is owed for
 * the leave, taken back by the return, and goes as the port lets go. */
TEST_CASE(a_leave_under_a_ports_hold_owes_the_off)
{
    for (int back = 0; back < 2; ++back) {
        start(false);
        supply_on();
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        ui_router_goto(SCREEN_OVERVIEW);
        frames(3u);
        CHECK(pd.on);
        CHECK(supply_screen_off_owed());
        if (back == 1) {
            ui_router_goto(SCREEN_ANALYSER);
            frame();
            CHECK(!supply_screen_off_owed());
        }
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frames(3u);
        CHECK_EQ(pd.on, back == 1);
    }
}

/* What ends a hold before its 2s: a stop, a touch loss, a port that takes
 * the supply, a PD mini gone, a set point moved, an output that comes on,
 * and the screen changed under the finger. */
TEST_CASE(a_hold_ends_with_what_it_would_switch_or_a_stop)
{
    for (int k = 0; k < 8; ++k) {
        start(true);
        at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
        frames(80u);
        CHECK(analyser_supply_held());
        switch (k) {
        case 0: supply_screen_cancel_on(); break;
        case 1: ui_router_cancel_gestures(); break;
        case 2: supply_screen_set_held(SUPPLY_HOLD_PAGE, true); break;
        case 3: pd.online = false; break;
        case 4: supply_screen_put(7.0f, 2.0f); break;
        case 5: supply_screen_put(6.0f, 1.0f); break;
        case 6: pd.on = true; break;
        default:
            ui_router_goto(SCREEN_OVERVIEW);
            ui_router_goto(SCREEN_ANALYSER);
            break;
        }
        frames(2u);
        CHECK(!analyser_supply_held());
        frames(60u);
        CHECK_EQ(pd.ons, 0u);
        at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        CHECK_EQ(pd.ons, 0u);
    }
}

/* Touch lost in the frame the hold completed: the ON nobody has collected
 * is withdrawn, one already collected stays asked. */
TEST_CASE(a_touch_loss_withdraws_an_on_not_yet_collected)
{
    start(true);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    for (int k = 0; k < 110 && !supply_screen_output_live(); ++k) {
        ui_router_tick(0.02f);
    }
    ui_router_cancel_gestures();
    CHECK(!supply_screen_output_live());
    CHECK(!supply_screen_poll_cmd(NULL));
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);

    start(true);
    pd.delay = 3;
    hold_on();
    ui_router_cancel_gestures();
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_RECEIVER);
    ui_router_goto(SCREEN_OVERVIEW);
    frames(6u);
    CHECK(!pd.on);
}

/* OFF by a second finger while the first holds another control, each box's
 * own hold among them; and with a list open over part of the row. */
TEST_CASE(off_acts_for_any_contact_and_beside_an_open_list)
{
    prog5v_cmd_t p5;

    start(true);
    supply_on();
    touch(TOUCH_EVENT_DOWN, 600, 32, 3u);       /* the port face held */
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 4u);
    frame();
    CHECK(!pd.on);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 4u);
    touch(TOUCH_EVENT_UP, 100, 300, 3u);

    /* A hold on ON that has fired and rests on the button: OFF by another
     * contact ends it, and no second ON follows. */
    pd.ons = 0u;
    hold_on();
    frames(3u);
    CHECK(pd.on);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 4u);
    frames(120u);
    CHECK(!pd.on);
    CHECK_EQ(pd.ons, 1u);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 4u);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);

    /* PROG 5V on, the bus list open: its part over the button is the
     * list's, the rest is OFF. */
    prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                       (uint8_t)PROG5V_HELD_NONE);
    frame();
    touch(TOUCH_EVENT_DOWN, 390, 32, 1u);
    touch(TOUCH_EVENT_UP, 390, 32, 1u);
    frame();
    (void)prog5v_box_poll_cmd(NULL);
    touch(TOUCH_EVENT_DOWN, 350, ANR_P5_Y + 10, 1u);
    CHECK(!prog5v_box_poll_cmd(NULL));
    touch(TOUCH_EVENT_UP, 0, 0, 1u);
    touch(TOUCH_EVENT_DOWN, 260, ANR_P5_Y + 10, 1u);
    CHECK(prog5v_box_poll_cmd(&p5));
    CHECK(p5.off);
    CHECK_EQ(p5.by, PROG5V_BY_RECEIVER);
}

TEST_CASE(prog_5v_keeps_its_own_hold_press_and_leave)
{
    prog5v_cmd_t p5;

    start(true);
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    CHECK(analyser_supply_held());
    at_mid(TOUCH_EVENT_MOVE, p5_button(), 1u);
    frames(60u);
    at_mid(TOUCH_EVENT_UP, p5_button(), 1u);
    CHECK(!analyser_supply_held());
    CHECK(!prog5v_box_poll_cmd(NULL));
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    frames(60u);
    touch(TOUCH_EVENT_MOVE, 100, 100, 1u);      /* slid off */
    CHECK(!analyser_supply_held());
    touch(TOUCH_EVENT_UP, 100, 100, 1u);
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    frames(104u);
    CHECK(prog5v_box_poll_cmd(&p5));
    CHECK(p5.on);
    CHECK_EQ(p5.by, PROG5V_BY_RECEIVER);
    at_mid(TOUCH_EVENT_UP, p5_button(), 1u);
    CHECK_EQ(pd.ons, 0u);                       /* the PD mini's is its own */
    ui_router_goto(SCREEN_OVERVIEW);
    CHECK(prog5v_box_poll_cmd(&p5));
    CHECK(p5.off);

    /* A port that takes the 5V ends the hold; a press then says why none
     * begins. */
    start(true);
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    frames(10u);
    prog5v_box_publish((uint8_t)PROG_SUPPLY_OFF, 21u, 1u);
    frame();
    CHECK(!analyser_supply_held());
    at_mid(TOUCH_EVENT_UP, p5_button(), 1u);
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    CHECK(strcmp(ui_router_alert(), TR(P5_LOCKED)) == 0);
    CHECK(!analyser_supply_held());
    at_mid(TOUCH_EVENT_UP, p5_button(), 1u);
}

TEST_CASE(a_held_supply_refuses_the_hold_and_takes_an_off)
{
    start(false);
    supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
    frame();
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    CHECK(!analyser_supply_held());
    CHECK(strcmp(ui_router_alert(), TR(SUP_HELD_REFUSED)) == 0);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    pd.on = true;
    frames(2u);
    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    frame();
    CHECK(!pd.on);
}

TEST_CASE(the_box_names_the_set_points_the_reading_and_the_missing_pd_mini)
{
    start(true);
    CHECK(strcmp(text(0), "SERVO SUPPLY J2: OFF") == 0);
    CHECK(strcmp(text(1), "SET 6.00V  LIMIT 2.00A") == 0);
    CHECK(strcmp(text(2), "6.00V ON") == 0);
    CHECK_EQ(analyser_supply_box().w, ANS_BOX_W);
    supply_on();
    CHECK(strcmp(text(0), "SERVO SUPPLY J2: ON") == 0);
    CHECK(strcmp(text(1), "6.01V  0.120A  0.72W") == 0);
    CHECK(strcmp(text(2), "6.00V OFF") == 0);
    /* On and not answering: no reading is made up, OFF stays. */
    pd.online = false;
    frame();
    CHECK(strcmp(text(1), "--V  --A  --W") == 0);
    CHECK(analyser_supply_button().w != 0);
    /* Off and not answering: no button. */
    pd.on = false;
    frame();
    CHECK(strcmp(text(1), "PD MINI NOT ANSWERING") == 0);
    CHECK_EQ(analyser_supply_button().w, 0);
    supply_screen_set_model(true);
    pd.online = true;                           /* the model's own answer */
    frame();
    CHECK(strcmp(text(1), "NO PD MINI SET UP") == 0);
    CHECK_EQ(analyser_supply_button().w, 0);
    touch(TOUCH_EVENT_DOWN, 680, 404, 1u);
    frames(110u);
    CHECK_EQ(pd.ons, 1u);                       /* the one above */
    /* A board without PROG 5V: the box alone, for servo and receiver. */
    start(false);
    CHECK(strcmp(text(0), "SERVO AND RECEIVER SUPPLY: OFF") == 0);
    CHECK_EQ(analyser_supply_box().w, ANS_ROW_W);
}

/* The amber pixels of the servo supply box's first line, drawn now. */
static int warn_ink(void)
{
    const gfx_rect_t r = analyser_supply_box();
    int n = 0;

    ui_router_invalidate();
    ui_router_render(&cv, 0);
    for (int y = r.y; y < r.y + 24; ++y) {
        for (int x = r.x; x < r.x + 200; ++x) {
            n += fb[(y + UI_BAND_H) * W + x] == ui_theme_color(UI_C_WARN);
        }
    }
    return n;
}

/* The one line: the pass-through on, an output mapped, no supply here.  It
 * refuses nothing. */
TEST_CASE(a_pass_through_without_servo_supply_says_so_and_arms_all_the_same)
{
    for (int carrier = 0; carrier < 2; ++carrier) {
        start(carrier == 1);
        g_enabled = true;                       /* on, nothing mapped */
        publish();
        CHECK(strstr(text(0), "OFF") != NULL);
        start(carrier == 1);
        pass_on();
        CHECK(strcmp(text(0), carrier == 1 ? TR(RXS_OFF_J2) : TR(RXS_OFF))
              == 0);
        pd.online = false;
        frame();
        CHECK(strcmp(text(0), TR(RXS_OWN)) == 0);
        g_asked = true;
        publish();
        CHECK(strcmp(text(0), TR(RXS_OWN)) == 0);
        g_asked = false;
        g_leaving = true;
        publish();
        CHECK(strcmp(text(0), TR(RXS_OWN)) == 0);
        /* The pass-through's own OFF is a stop as well. */
        CHECK(analyser_screen()->safe_at(500, 470));
        g_leaving = false;
        publish();
        CHECK(warn_ink() > 0);
        /* ARM takes it as before. */
        at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS), 1u);
        frames(104u);
        at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 1u);
        CHECK(outputs_armed_roles(&g_o) != 0u);
        pd.online = true;
        frame();
        supply_on();
        CHECK(strstr(text(0), ": ON") != NULL);
        CHECK_EQ(warn_ink(), 0);
        g_enabled = false;
        pd.on = false;
        publish();
        CHECK(strstr(text(0), "OFF") != NULL);
    }
}

/* An IOmcu without the receiver pages: no box, unless the output is on. */
TEST_CASE(the_box_hides_without_receiver_pages_and_never_with_the_output_on)
{
    rx_link_feed_t f;

    start(false);
    memset(&f, 0, sizeof(f));
    f.status = (uint8_t)RX_LINK_S_NO_PAGE;
    analyser_screen_feed(&f);
    frame();
    CHECK_EQ(analyser_supply_box().w, 0);
    CHECK_EQ(analyser_supply_button().w, 0);
    ui_router_render(&cv, 0);
    pd.on = true;
    frames(2u);
    CHECK(analyser_supply_box().w != 0);
    CHECK(analyser_supply_button().w != 0);
}

/* The whole run on the carrier: the supply on, ARM, the receiver's pulse on
 * PWM01, and the leave: SAFE, no pulse, the supply off. */
TEST_CASE(supply_on_arm_pulses_and_leaving_switches_everything_off)
{
    start(true);
    pass_on();
    supply_on();
    at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS), 1u);
    frames(104u);
    at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 1u);
    frames(3u);
    g_rc[0] = 1700u;
    frames(5u);
    CHECK(outputs_armed_roles(&g_o) != 0u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x000Fu);
    CHECK(outputs_pulse_us(&g_o, 0u) >= 1699u);
    CHECK(outputs_pulse_us(&g_o, 0u) <= 1701u);
    CHECK(pd.on);
    ui_router_goto(SCREEN_OVERVIEW);
    frames(2u);
    CHECK_EQ(outputs_armed_roles(&g_o), 0u);
    CHECK(!pd.on);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
}

/* The bench ARMED from RECEIVER by the 2s hold, the finger lifted. */
static void arm_here(void)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_SETTINGS);

    at_mid(TOUCH_EVENT_DOWN, r, 1u);
    frames(104u);
    at_mid(TOUCH_EVENT_UP, r, 1u);
    frames(3u);
    CHECK(outputs_armed_roles(&g_o) != 0u);
}

/* DISARM's press, no lift: SAFE and the PD mini off whoever switched it on,
 * on both boards; the pass-through stays on and nothing comes on again. */
TEST_CASE(disarm_switches_the_servo_supply_off_whoever_switched_it_on)
{
    static const supply_by_t by[] = { SUPPLY_BY_RECEIVER, SUPPLY_BY_SUPPLY,
                                      SUPPLY_BY_NONE };

    for (int carrier = 0; carrier < 2; ++carrier) {
        for (size_t k = 0u; k < sizeof(by) / sizeof(by[0]); ++k) {
            start(carrier == 1);
            pass_on();
            if (by[k] == SUPPLY_BY_RECEIVER) {
                supply_on();
            } else {
                pd.on = true;
                publish();
                supply_screen_claim(by[k]);
            }
            arm_here();
            CHECK(pd.on);
            at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
            frame();
            CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            CHECK(!pd.on);
            CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
            frames(150u);                       /* the finger stays */
            CHECK(!pd.on);
            CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            CHECK(g_enabled && rxp_ui_state()->enabled);
            at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
        }
    }
}

/* PROG 5V as the IOmcu runs it: an ON lands after pd.delay frames, an OFF
 * at once and takes back an ON on its way. */
static struct {
    bool on;
    int  coming;        /* frames until an ON taken lands, or -1 */
} p5v;

/* A frame, and PROG 5V's part of it. */
static void frame_p5(void)
{
    prog5v_cmd_t c;

    frame();
    if (p5v.coming >= 0 && p5v.coming-- == 0) {
        p5v.on = true;
    }
    if (prog5v_box_poll_cmd(&c)) {
        if (c.off) {
            p5v.on = false;
            p5v.coming = -1;
        } else if (c.on) {
            p5v.coming = pd.delay;
        }
    }
    prog5v_box_publish((uint8_t)(p5v.on ? PROG_SUPPLY_ON : PROG_SUPPLY_OFF),
                       21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_set_on_coming(p5v.on || p5v.coming >= 0);
}

/* DISARM by a second finger, 1 to 114 frames into a hold on either ON, the
 * servo supply's and PROG 5V's: the hold ends, and an ON 0 to 3 frames on its
 * way goes back.  Both supplies are off in the frame after and stay off. */
TEST_CASE(disarm_takes_back_a_hold_and_an_on_on_its_way)
{
    for (int p5 = 0; p5 < 2; ++p5) {
        for (int delay = 0; delay < 4; ++delay) {
            /* The delay counts once the hold is complete, at 2s. */
            for (unsigned at = delay == 0 ? 1u : 98u; at < 115u; ++at) {
                start(true);
                pass_on();
                arm_here();
                pd.delay = delay;
                p5v.on = false;
                p5v.coming = -1;
                const gfx_rect_t r = p5 != 0 ? p5_button()
                                             : analyser_supply_button();

                at_mid(TOUCH_EVENT_DOWN, r, 1u);
                CHECK(analyser_supply_held());
                for (unsigned n = 0u; n < at; ++n) {
                    frame_p5();
                }
                if (delay == 0 && at == 114u) {     /* it does switch on */
                    CHECK(p5 != 0 ? p5v.on : pd.on);
                }
                at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS),
                       2u);
                for (unsigned n = 0u; n < 120u; ++n) {
                    frame_p5();
                    CHECK(!pd.on && !p5v.on);
                }
                at_mid(TOUCH_EVENT_UP, r, 1u);
                at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
                CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            }
        }
    }
}

/* PROG 5V, which feeds the receiver on the carrier: on, or its ON asked by
 * a hold and not read back, DISARM asks it off; off, it asks nothing of
 * either supply. */
TEST_CASE(disarm_switches_prog_5v_off_and_asks_nothing_of_what_is_off)
{
    const gfx_rect_t arm_r = ui_footer_rect(UI_FOOTER_SETTINGS);
    prog5v_cmd_t p5;

    for (int st = 0; st < 3; ++st) {
        start(true);
        pass_on();
        arm_here();
        if (st == 1) {
            prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                               (uint8_t)PROG5V_HELD_NONE);
        } else if (st == 2) {
            prog5v_box_ask_on(PROG5V_BY_RECEIVER);
        }
        frame();
        at_mid(TOUCH_EVENT_DOWN, arm_r, 2u);
        const bool asked = prog5v_box_poll_cmd(&p5);

        CHECK_EQ(asked, st != 0);
        if (asked) {
            CHECK(p5.off && !p5.on);
        }
        frames(4u);
        CHECK_EQ(outputs_armed_roles(&g_o), 0u);
        CHECK_EQ(pd.offs, 0u);
        at_mid(TOUCH_EVENT_UP, arm_r, 2u);
    }
}

/* STOP with the supply on and with its ON on the way. */
TEST_CASE(a_stop_switches_it_off_and_leaves_nothing_owed)
{
    for (int delay = 0; delay < 4; ++delay) {
        start(true);
        pd.delay = 3;
        hold_on();
        at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
        frames((unsigned)delay * 2u);
        touch(TOUCH_EVENT_DOWN, W - 90, 30 - UI_BAND_H, 2u);
        touch(TOUCH_EVENT_UP, W - 90, 30 - UI_BAND_H, 2u);
        frames(10u);
        CHECK(!pd.on);
        CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
        ui_router_goto(SCREEN_OVERVIEW);
        frame();
        CHECK_EQ(pd.offs, 0u);                  /* nothing left to switch */
    }
}

/* The row's lines end left of their buttons, at the widest values. */
TEST_CASE(the_lines_fit_beside_the_button_in_both_languages)
{
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        for (int carrier = 0; carrier < 2; ++carrier) {
            start(carrier == 1);
            ui_text_set_language((ui_lang_t)l);
            supply_screen_put(20.0f, 5.0f);
            for (int st = 0; st < 5; ++st) {
                pd.on = st == 1;
                pd.online = st != 2;
                supply_screen_set_model(st == 3);
                if (st == 4) {
                    pass_on();
                }
                publish();
                const gfx_rect_t r = analyser_supply_box();
                const int room = r.w - PROG5V_BOX_BTN_W - 4;

                for (int k = 0; k < 2; ++k) {
                    CHECK(gfx_text_width(UI_FONT_FINE, text(k), 1) <= room);
                }
                CHECK(gfx_text_width(&gfx_font_10x20, text(2), 1)
                      <= PROG5V_BOX_BTN_W);
                ui_router_invalidate();
                ui_router_render(&cv, 0);
            }
            supply_screen_set_model(false);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The output goes off under the finger that switched it on: the press is
 * over, and no second hold runs from it. */
TEST_CASE(an_output_lost_under_the_resting_finger_starts_no_new_hold)
{
    start(true);
    hold_on();
    frames(4u);
    touch(TOUCH_EVENT_MOVE, 100, 200, 1u);      /* fired: the lift is its own */
    CHECK(analyser_supply_held());
    at_mid(TOUCH_EVENT_MOVE, analyser_supply_button(), 1u);
    pd.on = false;                              /* a trip */
    frames(130u);
    CHECK(!analyser_supply_held());
    CHECK_EQ(pd.ons, 1u);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
}

/* The finger that held ON for its 2s moves on the button, which reads OFF by
 * then, and lifts: neither is a press, and the supply stays on. */
TEST_CASE(the_resting_fingers_move_and_lift_switch_nothing_off)
{
    start(true);
    hold_on();
    frames(4u);
    CHECK(pd.on);
    at_mid(TOUCH_EVENT_MOVE, analyser_supply_button(), 1u);
    frames(3u);
    CHECK(pd.on);
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    frames(3u);
    CHECK(pd.on);
    CHECK_EQ(pd.offs, 0u);
}

/* MAPPING with servo PWM outputs bound, the receiver list of the first open. */
static void map_list_open(void)
{
    bind_reading_t r;
    uint8_t servo = 0u;

    while (strcmp(outbind_protos()[servo].name, "SERVO PWM") != 0) {
        ++servo;
    }
    memset(&r, 0, sizeof(r));
    outbind_init(&r.bind);
    outbind_set_board(&r.bind, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&r.bind, servo);
    CHECK(outbind_toggle(&r.bind, 0u));
    r.state = BIND_READ_OK;
    outputs_screen_set_reading(&r);
    touch(TOUCH_EVENT_DOWN, AN_TAB_X(2), IN_TAB_Y, 1u);
    touch(TOUCH_EVENT_UP, AN_TAB_X(2), IN_TAB_Y, 1u);
    CHECK_EQ(analyser_map_count(), 1u);
    at_mid(TOUCH_EVENT_DOWN, analyser_map_face(0u), 1u);
    at_mid(TOUCH_EVENT_UP, analyser_map_face(0u), 1u);
    CHECK(rx_pick_is_open());
}

/* OFF of both supplies under the receiver list of MAPPING acts on the press,
 * on a board with PROG 5V and on one without. */
TEST_CASE(off_acts_on_the_press_while_the_receiver_list_is_open)
{
    for (int carrier = 0; carrier < 2; ++carrier) {
        start(carrier != 0);
        supply_on();
        map_list_open();
        at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 2u);
        frame();
        CHECK(!pd.on);
        CHECK_EQ(pd.offs, 1u);
        at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 2u);
        if (carrier != 0) {
            prog5v_cmd_t p5;

            prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                               (uint8_t)PROG5V_HELD_NONE);
            frame();
            (void)prog5v_box_poll_cmd(NULL);
            CHECK(rx_pick_is_open());
            at_mid(TOUCH_EVENT_DOWN, p5_button(), 2u);
            CHECK(prog5v_box_poll_cmd(&p5));
            CHECK(p5.off);
            at_mid(TOUCH_EVENT_UP, p5_button(), 2u);
        }
    }
}

/* DISARM under the open receiver list acts on the press. */
TEST_CASE(disarm_acts_on_the_press_while_the_receiver_list_is_open)
{
    const gfx_rect_t arm_r = ui_footer_rect(UI_FOOTER_SETTINGS);

    start(false);
    pass_on();
    at_mid(TOUCH_EVENT_DOWN, arm_r, 1u);
    frames(105u);
    at_mid(TOUCH_EVENT_UP, arm_r, 1u);
    CHECK(outputs_armed_roles(&g_o) != 0u);
    map_list_open();
    at_mid(TOUCH_EVENT_DOWN, arm_r, 2u);
    frame();
    CHECK_EQ(outputs_armed_roles(&g_o), 0u);
    at_mid(TOUCH_EVENT_UP, arm_r, 2u);
}

/* PROG 5V on and held by a programming port's session: its button is no OFF
 * and asks nothing. */
TEST_CASE(prog_5v_held_by_a_port_takes_no_off)
{
    start(true);
    prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u, 0u);
    frame();
    (void)prog5v_box_poll_cmd(NULL);
    CHECK(!analyser_screen()->safe_at(260, ANR_P5_Y + 10));
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    CHECK(!prog5v_box_poll_cmd(NULL));
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), TR(P5_LOCKED)) == 0);
    at_mid(TOUCH_EVENT_UP, p5_button(), 1u);
    frame();
    CHECK(!prog5v_box_poll_cmd(NULL));
}

/* The screen drawn, and its pixel at @p dx, @p dy of the rectangle @p b. */
static gfx_color_t drawn_px(gfx_rect_t b, int dx, int dy)
{
    ui_router_render(&cv, 0);
    return fb[(b.y + UI_BAND_H + dy) * W + b.x + dx];
}

/* PROG 5V ON on a low input holds nothing and says why. */
TEST_CASE(prog_5v_on_a_low_input_begins_no_hold)
{
    start(true);
    prog5v_box_publish_input(5100u);
    frame();
    at_mid(TOUCH_EVENT_DOWN, p5_button(), 1u);
    CHECK(!analyser_supply_held());
    CHECK(prog5v_box_input_is(ui_router_alert())
          || strcmp(ui_router_alert(), prog5v_box_input_why()) == 0);
    prog5v_box_publish_input(0u);
}

/* The router's word for a press on an OFF, the list's cover included. */
TEST_CASE(safe_at_names_each_off_and_no_on)
{
    const ui_screen_t *scr = analyser_screen();
    const gfx_rect_t sv = { ANS_ROW_X + ANS_ROW_W - 100, ANR_P5_Y + 10, 1, 1 };

    start(true);
    CHECK(!scr->safe_at(sv.x, sv.y));
    CHECK(!scr->safe_at(260, sv.y));
    supply_on();
    prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                       (uint8_t)PROG5V_HELD_NONE);
    CHECK(scr->safe_at(sv.x, sv.y));
    CHECK(scr->safe_at(260, sv.y));
    CHECK(scr->safe_at(350, sv.y));
    CHECK(!scr->safe_at(sv.x, 200));
    touch(TOUCH_EVENT_DOWN, 390, 32, 1u);       /* the bus list opens */
    touch(TOUCH_EVENT_UP, 390, 32, 1u);
    CHECK(scr->safe_at(260, sv.y));
    CHECK(!scr->safe_at(350, sv.y));
    /* The list's empty corner reaches under the servo supply's button,
     * which is drawn over it: the whole button is OFF. */
    const gfx_rect_t b = analyser_supply_button();

    CHECK(scr->safe_at(b.x + 4, b.y + 10));
    frames(20u);                                /* the flash runs out */
    CHECK_EQ(drawn_px(b, 4, 10),
             ui_action_fill(UI_ACTION_ACTIVE));
    touch(TOUCH_EVENT_DOWN, b.x + 4, b.y + 10, 1u);
    frame();
    CHECK(!pd.on);
    touch(TOUCH_EVENT_UP, b.x + 4, b.y + 10, 1u);
    /* ON takes no press under the list and is not drawn; the list closed,
     * or one that does not reach it, it is. */
    frames(20u);
    CHECK_EQ(drawn_px(b, 60, 10), ui_theme_color(UI_C_PANEL));
    touch(TOUCH_EVENT_DOWN, b.x + 60, b.y + 10, 1u);    /* closes the list */
    CHECK(!analyser_supply_held());
    touch(TOUCH_EVENT_UP, b.x + 60, b.y + 10, 1u);
    CHECK_EQ(drawn_px(b, 60, 10), ui_action_fill(UI_ACTION_AVAILABLE));
    touch(TOUCH_EVENT_DOWN, 600, 32, 1u);               /* the port list */
    touch(TOUCH_EVENT_UP, 600, 32, 1u);
    CHECK_EQ(drawn_px(b, 60, 10), ui_action_fill(UI_ACTION_AVAILABLE));
}

/* The entry draws the row, so its first ticks report no change; a new
 * reading of an output that is on does, one of an output that is off not. */
TEST_CASE(a_row_that_did_not_change_asks_for_no_repaint)
{
    supply_state_t st;

    start(true);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_ANALYSER);
    CHECK(!analyser_supply_tick(0.02f, true));
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.v = 0.02f;
    supply_screen_push(&st);
    CHECK(!analyser_supply_tick(0.02f, true));
    prog5v_box_reading(true, 5020u, 12, 7u);    /* PROG 5V's own */
    CHECK(analyser_supply_tick(0.02f, true));
    CHECK(!analyser_supply_tick(0.02f, true));
    supply_on();
    frames(20u);
    CHECK(!analyser_supply_tick(0.02f, true));
    st.output = true;
    st.v = 5.98f;
    supply_screen_push(&st);
    CHECK(analyser_supply_tick(0.02f, true));
    CHECK(!analyser_supply_tick(0.02f, true));
}

/* A value that did not arrive reads --, and the watts with it. */
TEST_CASE(a_value_missing_from_the_reading_is_not_made_up)
{
    supply_state_t st;

    start(true);
    supply_on();
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.output = true;
    st.v = 6.01f;
    st.i = 0.12f;
    st.ok = SUPPLY_OK_VOLTAGE;
    supply_screen_push(&st);
    CHECK(strcmp(text(1), "6.01V  --A  --W") == 0);
    st.ok = SUPPLY_OK_CURRENT;
    supply_screen_push(&st);
    CHECK(strcmp(text(1), "--V  0.120A  --W") == 0);
}

/* The carrier before its PROG 5V state is read; and the box drawn dimmed
 * while a port holds the supply, lit under a hold. */
TEST_CASE(the_carrier_without_a_prog_5v_state_and_a_held_supply_are_drawn)
{
    start(false);
    supply_screen_set_ports_own(true);
    CHECK(strcmp(text(0), "SERVO SUPPLY J2: OFF") == 0);
    const gfx_rect_t b = analyser_supply_button();
    const gfx_color_t green = drawn_px(b, 20, 6);

    supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
    frame();
    const gfx_color_t dim = drawn_px(b, 20, 6);

    CHECK(dim != green);
    supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
    frame();
    at_mid(TOUCH_EVENT_DOWN, b, 1u);
    frames(50u);
    const gfx_color_t held = drawn_px(b, 20, 6);

    CHECK(held != green);
    CHECK(held != dim);
}

int main(void)
{
    RUN(a_2s_hold_switches_the_servo_supply_on_and_a_press_off);
    RUN(a_hold_let_go_or_slid_off_asks_nothing);
    RUN(leaving_switches_off_what_receiver_switched_on_in_every_order);
    RUN(an_on_asked_and_not_collected_goes_with_the_leave);
    RUN(leaving_leaves_an_output_receiver_did_not_switch_on);
    RUN(a_leave_under_a_ports_hold_owes_the_off);
    RUN(a_hold_ends_with_what_it_would_switch_or_a_stop);
    RUN(a_touch_loss_withdraws_an_on_not_yet_collected);
    RUN(off_acts_for_any_contact_and_beside_an_open_list);
    RUN(prog_5v_keeps_its_own_hold_press_and_leave);
    RUN(a_held_supply_refuses_the_hold_and_takes_an_off);
    RUN(the_box_names_the_set_points_the_reading_and_the_missing_pd_mini);
    RUN(a_pass_through_without_servo_supply_says_so_and_arms_all_the_same);
    RUN(the_box_hides_without_receiver_pages_and_never_with_the_output_on);
    RUN(supply_on_arm_pulses_and_leaving_switches_everything_off);
    RUN(disarm_switches_the_servo_supply_off_whoever_switched_it_on);
    RUN(disarm_takes_back_a_hold_and_an_on_on_its_way);
    RUN(disarm_switches_prog_5v_off_and_asks_nothing_of_what_is_off);
    RUN(a_stop_switches_it_off_and_leaves_nothing_owed);
    RUN(the_lines_fit_beside_the_button_in_both_languages);
    RUN(an_output_lost_under_the_resting_finger_starts_no_new_hold);
    RUN(the_resting_fingers_move_and_lift_switch_nothing_off);
    RUN(prog_5v_held_by_a_port_takes_no_off);
    RUN(off_acts_on_the_press_while_the_receiver_list_is_open);
    RUN(disarm_acts_on_the_press_while_the_receiver_list_is_open);
    RUN(prog_5v_on_a_low_input_begins_no_hold);
    RUN(safe_at_names_each_off_and_no_on);
    RUN(a_row_that_did_not_change_asks_for_no_repaint);
    RUN(a_value_missing_from_the_reading_is_not_made_up);
    RUN(the_carrier_without_a_prog_5v_state_and_a_held_supply_are_drawn);
    return test_summary("analyser_supply");
}
