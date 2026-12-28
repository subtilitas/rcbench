/**
 * @file
 * @brief The servo node's ports S1 to S9 in SERVO's PORT list and as the
 *        stored target (servo_node_target.h): listed while SERVO NODE is
 *        ON, picked only from a linked board 4 node, refused under the
 *        TARGET lock and while a programmer holds the setting, and a
 *        stored node target that ARM refuses and never turns into a local
 *        output.
 *
 * Cases:
 * - with_servo_node_off_the_list_holds_the_local_ports_only
 * - with_no_node_linked_the_node_ports_are_listed_and_refused
 * - a_board_3_node_offers_no_port
 * - a_board_4_node_port_is_picked_and_named_on_the_port_line
 * - a_pick_is_refused_while_armed_and_while_a_programmer_holds_the_port
 * - a_stored_node_target_refuses_arm_and_never_falls_back_to_the_outputs
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_screen_rig.h"

#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_ref.h"
#include "prog_choice.h"
#include "servo_node_target.h"
#include "wireless_srv.h"
#include "../../shared/ui/servo_node/servo_node_target_test.h"

/** @brief The list with the node's ports: 5 local entries and S1 to S9. */
#define NODE_LIST (1 + (int)LINK_PG_PORTS_MAX + (int)PORT_REF_NODE_PORTS)

/** @brief The node as SETUP > WIRELESS reads it: SERVO NODE ON, and a
 *         current frame from IOmcu board @p board (0: no frame). */
static void node(uint8_t board)
{
    settings_set(SET_SNODE_EN, 1.0f);
    static srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.fresh = board != 0u;
    v.f.board = board;
    wireless_pane_set_srv(&v);
}

/** @brief SERVO NODE OFF and no view. */
static void no_node(void)
{
    settings_set(SET_SNODE_EN, 0.0f);
    wireless_pane_set_srv(NULL);
}

/** @brief A fresh SERVO screen on LIVE with no node. */
static void live(void)
{
    fresh();
    ui_router_init();
    no_node();
    go(SERVO_FN_LIVE);
}

/** @brief A tap on the PORT button. */
static void tap_port(void) { tap(SV_PORT_X, SV_PORT_Y); }

/** @brief A tap on entry @p i of the port list. */
static void tap_choice(int i)
{
    const gfx_rect_t r = servo_screen_port_choice_rect(i);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

/** @brief The alert band's text, "" for none. */
static const char *alert(void)
{
    const char *a = ui_router_alert();
    return a != NULL ? a : "";
}

/** @brief Whether rectangles @p a and @p b share a pixel. */
static bool overlap(gfx_rect_t a, gfx_rect_t b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h
           && b.y < a.y + a.h;
}

static bool s_held;

static bool hold_target(setting_id_t id)
{
    return s_held && id == SET_SERVO_TARGET;
}

/* SERVO NODE OFF in SETUP > WIRELESS: OUTPUTS and PROG PORT 1 to 4 only,
 * as on a panel with no node. */
TEST_CASE(with_servo_node_off_the_list_holds_the_local_ports_only)
{
    live();
    CHECK(!servo_node_target_listed());
    tap_port();
    CHECK_EQ(servo_screen_port_choices(), 1 + (int)LINK_PG_PORTS_MAX);
    CHECK_STR_EQ(servo_screen_port_choice(5, NULL), "");
}

/* SERVO NODE ON, no frame from the node: NODE S1 to S9 are listed as a
 * 3 x 3 grid right of the local entries, inside the list, apart from each
 * other and from CANCEL, each refused; a tap names the reason and leaves
 * the target. */
TEST_CASE(with_no_node_linked_the_node_ports_are_listed_and_refused)
{
    live();
    node(0u);
    tap_port();
    CHECK_EQ(servo_screen_port_choices(), NODE_LIST);
    for (int i = 0; i < NODE_LIST; ++i) {
        const gfx_rect_t r = servo_screen_port_choice_rect(i);
        CHECK(r.x >= SV_OV_AREA.x && r.y >= SV_OV_AREA.y
              && r.x + r.w <= SV_OV_AREA.x + SV_OV_AREA.w
              && r.y + r.h <= SV_OV_AREA.y + SV_OV_AREA.h);
        CHECK(r.h >= UI_TAP_MIN);
        CHECK(!overlap(r, (gfx_rect_t){ CH_CANCEL_X - 80, CH_CANCEL_Y - 24,
                                        160, 48 }));
        for (int j = 0; j < i; ++j) {
            CHECK(!overlap(r, servo_screen_port_choice_rect(j)));
        }
    }
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        bool refused = false;
        char want[16];
        snprintf(want, sizeof(want), "NODE S%u", k);
        CHECK_STR_EQ(servo_screen_port_choice(4 + (int)k, &refused), want);
        CHECK(refused);
        /* Its name fits its key: 8 cells of 10px and the key's padding. */
        CHECK(servo_screen_port_choice_rect(4 + (int)k).w
              >= (int)strlen("MODUL S9") * 10 + 8);
    }
    tap_choice(7);                      /* NODE S3 */
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    CHECK(strstr(alert(), "NODE S3: NO SERVO NODE LINKED") == alert());
    CHECK_EQ(servo_screen_port_choices(), NODE_LIST);
}

/* A linked node whose IOmcu is board 3: its ports are not offered here
 * (SERVO NODE and WIRELESS keep it); the reason names the board. */
TEST_CASE(a_board_3_node_offers_no_port)
{
    live();
    node(OUTBIND_BOARD_RSN);
    tap_port();
    CHECK_EQ(servo_screen_port_choices(), NODE_LIST);
    for (int i = 5; i < NODE_LIST; ++i) {
        bool refused = false;
        (void)servo_screen_port_choice(i, &refused);
        CHECK(refused);
    }
    tap_choice(13);                     /* NODE S9 */
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    CHECK(strstr(alert(), "BOARD 3") != NULL);
    CHECK(!servo_node_target_pick(9u, false));
    char why[96];
    CHECK(servo_node_target_refusal(1u, why, sizeof(why)));
    CHECK(strstr(why, "SERVO NODE(9x)") != NULL);
}

/* A linked board 4 node: a pick of S3 is SET_SERVO_TARGET 7, saved; the
 * list closes and shows S3 as the current one next time; the PORT line
 * reads NODE S3 (MODUL S3 in German) in the warning colour, since no SERVO
 * screen of this build drives a node port. */
TEST_CASE(a_board_4_node_port_is_picked_and_named_on_the_port_line)
{
    live();
    node(OUTBIND_BOARD_RSN9);
    (void)settings_save();
    tap_port();
    bool refused = true;
    CHECK_STR_EQ(servo_screen_port_choice(7, &refused), "NODE S3");
    CHECK(!refused);
    tap_choice(7);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 7);
    CHECK_EQ(servo_node_target(), 3u);
    CHECK(settings_save_asked());
    CHECK_EQ(servo_screen_port_choices(), -1);
    char line[48];
    CHECK(servo_screen_port_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "NODE S3");
    ui_text_set_language(UI_LANG_DE);
    CHECK(servo_screen_port_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "MODUL S3");
    ui_text_set_language(UI_LANG_EN);
    /* The local programming port stays unchosen: no PROG port, no PWM. */
    CHECK_EQ(prog_choice_port(), 0u);
    /* Back to OUTPUTS from the list. */
    tap_port();
    tap_choice(0);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    /* S1 and S9, the ends. */
    CHECK(servo_node_target_pick(1u, false));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 5);
    CHECK(servo_node_target_pick(9u, false));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 13);
    CHECK(!servo_node_target_pick(0u, false));
    CHECK(!servo_node_target_pick(10u, false));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 13);
}

/* ARMED, the PORT button opens nothing; the pick itself refuses under the
 * lock and while a programmer holds the setting, even with the node
 * there. */
TEST_CASE(a_pick_is_refused_while_armed_and_while_a_programmer_holds_the_port)
{
    fresh_armed();
    ui_router_init();
    node(OUTBIND_BOARD_RSN9);
    go(SERVO_FN_LIVE);
    servo_screen_set_armed(true);
    CHECK(prog_choice_locked());
    tap_port();
    CHECK_EQ(servo_screen_port_choices(), -1);
    CHECK(!servo_node_target_pick(3u, prog_choice_locked()));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);

    live();
    node(OUTBIND_BOARD_RSN9);
    s_held = true;
    settings_set_hold(hold_target);
    CHECK(!servo_node_target_pick(3u, false));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    settings_set_hold(NULL);
    s_held = false;
    CHECK(servo_node_target_pick(3u, false));
}

/* A stored NODE S3 stays NODE S3 whatever the node does: absent, OFF,
 * board 3 or board 4.  The port line names it in the warning colour, ARM's
 * hold sends no ARM and the band says why, and the target never becomes
 * the local outputs (0).  On board 4 LIVE and SWEEP name what the port
 * lacks (here the channel stream); TEST drives local ports only. */
TEST_CASE(a_stored_node_target_refuses_arm_and_never_falls_back_to_the_outputs)
{
    static const struct {
        bool        on;     /* SERVO NODE ON */
        uint8_t     board;  /* the frame's board, 0 none */
        const char *why;    /* a part of the band's line */
    } k_cases[] = {
        { false, 0u, "NO SERVO NODE LINKED" },
        { true, 0u, "NO SERVO NODE LINKED" },
        { true, OUTBIND_BOARD_RSN, "BOARD 3" },
        { true, OUTBIND_BOARD_RSN9, "SENDS NO CHANNELS" },
    };
    static const servo_fn_t k_fn[] = { SERVO_FN_LIVE, SERVO_FN_SWEEP };
    for (size_t c = 0; c < sizeof(k_cases) / sizeof(k_cases[0]); ++c) {
        for (size_t f = 0; f < sizeof(k_fn) / sizeof(k_fn[0]); ++f) {
            live();
            settings_set(SET_SERVO_TARGET, 7.0f);
            if (k_cases[c].on) {
                node(k_cases[c].board);
            }
            go(k_fn[f]);
            char line[48];
            CHECK(servo_screen_port_line(line, sizeof(line)));
            CHECK_STR_EQ(line, "NODE S3");
            const char *why = servo_node_target_arm_refusal();
            CHECK(why != NULL && strstr(why, k_cases[c].why) != NULL);
            servo_cmd_t junk;
            while (servo_screen_take(&junk)) { }
            arm_press();
            hold_for(UI_HOLD_S + 0.3f);
            arm_release();
            hold_for(0.2f);
            servo_cmd_t cmd;
            bool armed = false;
            while (servo_screen_take(&cmd)) {
                armed = armed || cmd.kind == SERVO_CMD_ARM;
            }
            CHECK(!armed);
            CHECK(!servo_screen_arm_asked());
            CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 7);
            CHECK_EQ(prog_choice_want_target(), 0u);
        }
    }
    /* TEST on the same port: local ports only. */
    live();
    settings_set(SET_SERVO_TARGET, 7.0f);
    node(OUTBIND_BOARD_RSN9);
    go(SERVO_FN_TEST);
    const char *why = servo_node_target_arm_refusal();
    CHECK(why != NULL && strstr(why, "LOCAL PORTS ONLY") != NULL);
    /* The port itself is there: its line warns of nothing on a screen
     * that has no ARM of its own for it; with the node gone it does. */
    static const servo_fn_t k_no_arm[] = { SERVO_FN_HUB, SERVO_FN_TEST,
                                           SERVO_FN_KST, SERVO_FN_HITEC };
    char at[48];
    for (size_t f = 0; f < sizeof(k_no_arm) / sizeof(k_no_arm[0]); ++f) {
        go(k_no_arm[f]);
        CHECK(!servo_screen_port_line(at, sizeof(at)));
        CHECK_STR_EQ(at, "NODE S3");
        CHECK(servo_node_target_port_refusal() == NULL);
        CHECK(servo_node_target_arm_refusal() != NULL);
    }
    live();
    settings_set(SET_SERVO_TARGET, 7.0f);
    for (size_t f = 0; f < sizeof(k_no_arm) / sizeof(k_no_arm[0]); ++f) {
        go(k_no_arm[f]);
        CHECK(servo_screen_port_line(at, sizeof(at)));
    }
    /* A local target refuses nothing here. */
    live();
    CHECK(servo_node_target_arm_refusal() == NULL);
    CHECK_EQ(servo_node_target(), 0u);
}

int main(void)
{
    RUN(with_servo_node_off_the_list_holds_the_local_ports_only);
    RUN(with_no_node_linked_the_node_ports_are_listed_and_refused);
    RUN(a_board_3_node_offers_no_port);
    RUN(a_board_4_node_port_is_picked_and_named_on_the_port_line);
    RUN(a_pick_is_refused_while_armed_and_while_a_programmer_holds_the_port);
    RUN(a_stored_node_target_refuses_arm_and_never_falls_back_to_the_outputs);
    return test_summary("servo_node_target");
}
