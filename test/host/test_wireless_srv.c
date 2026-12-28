/**
 * @file
 * @brief SETUP > WIRELESS > SERVO NODE (wireless_srv.h): the entry's rows, its
 *         setting, its state words, the node's live rows, ARM NODE and SAFE
 *         NODE.
 *
 * The failures this is about: an ARMED node or a rail on that the entry's
 * word hides behind LINKED, a stale state shown as current, a board 4
 * named as board 3, a port's number off by one, an ARM NODE hold taken
 * without a node state or while the panel stands stopped, an ARM refused
 * without a word on the band, a state word wider than its 25 cells in
 * either language, and a RESET that drops the bind.
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"

#include "link_pages_power.h"
#include "wl_search.h"

#include "wireless_srv.h"
#include "srv_bond.h"

/** @brief A view of a linked node: board 4, SAFE, the heartbeat on. */
static srv_view_t linked(void)
{
    srv_view_t v;
    memset(&v, 0, sizeof v);
    v.link = SRV_LINK_UP;
    snprintf(v.bound_addr, sizeof v.bound_addr, "A0:B1:C2:7F:3A:10 R");
    snprintf(v.bound_name, sizeof v.bound_name, "rcbench-srv-3A10");
    v.info_role = RCNODE_ROLE_SERVO;
    v.info_proto = RCNODE_PROTO;
    v.info_board = RCNODE_BOARD_ES3C28P;
    v.fresh = true;
    v.alive = true;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.arm = RCNODE_SRV_SAFE;
    v.f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    v.f.board = 4u;
    v.f.minor = 47u;
    v.f.fitted = 0x01FFu;
    v.f.rail_mv = 0u;
    v.f.vin_mv = 14950u;
    return v;
}

static void value(const ui_setlist_custom_t *r, char *out, size_t n)
{
    out[0] = '\0';
    r->value_text(out, n);
}

TEST_CASE(the_entry_shows_its_rows_under_on)
{
    fresh_hub();
    wireless_pane_set_srv(NULL);
    wl_row_t rows[WL_ENTRY_ROWS_MAX];
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_SRV, rows, WL_ENTRY_ROWS_MAX), 1);
    CHECK_EQ(rows[0].id, SET_SNODE_EN);
    CHECK(!settings_get_bool(SET_SNODE_EN));
    settings_set(SET_SNODE_EN, 1.0f);
    /* BOND, PAIR NODE and FORGET BOND after BOUND NODE; NOT THE SAME
     * NUMBER only while a number shows. */
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_SRV, rows, WL_ENTRY_ROWS_MAX), 15);
    CHECK(rows[1].custom == &wireless_srv_scan_row);
    CHECK(rows[2].custom == &wireless_srv_bind_row);
    CHECK(rows[3].custom == &wireless_srv_bond_row);
    CHECK(rows[4].custom == &wireless_srv_pair_row);
    CHECK(rows[5].custom == &wireless_srv_forget_row);
    CHECK(rows[6].custom == &wireless_srv_link_row);
    CHECK(rows[7].custom == &wireless_srv_iomcu_row);
    CHECK(rows[8].custom == &wireless_srv_state_row);
    CHECK(rows[9].custom == &wireless_srv_rail_row);
    CHECK(rows[10].custom == &wireless_srv_vin_row);
    CHECK(rows[11].custom == &wireless_srv_ports_row);
    CHECK(rows[12].custom == &wireless_srv_faults_row);
    CHECK(rows[13].custom == &wireless_srv_arm_row);
    CHECK(rows[14].custom == &wireless_srv_safe_row);
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_SRV, NULL, 0), 15);
    CHECK_EQ(wireless_pane_entry_of(SET_SNODE_EN), WL_ENTRY_SRV);
    char buf[32];
    CHECK_STR_EQ(wireless_pane_name(WL_ENTRY_SRV, buf, sizeof buf),
                 TR(SNODE_ENTRY));
}

TEST_CASE(the_live_rows_read_the_frame)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v = linked();
    wireless_pane_set_srv(&v);
    char buf[48];
    value(&wireless_srv_link_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "LINKED, HB ON");
    value(&wireless_srv_iomcu_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "4 SERVO NODE(9x) 4.47");
    value(&wireless_srv_state_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "SAFE");
    value(&wireless_srv_rail_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "OFF");
    value(&wireless_srv_vin_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "14.95V");
    value(&wireless_srv_ports_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "NONE");
    value(&wireless_srv_faults_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "NONE");

    v.f.board = 3u;
    v.f.arm = RCNODE_SRV_ARMED;
    v.f.flags |= RCNODE_SF_RAIL;
    v.f.rail_mv = 6020u;
    v.f.port_on = 0x0101u;   /* S1 and S9 */
    v.f.faults = 0x0004u;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_iomcu_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "3 CORE2350B 4.47");
    value(&wireless_srv_state_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "ARMED");
    value(&wireless_srv_rail_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "ON 6.02V");
    value(&wireless_srv_ports_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "S1 S9");
    value(&wireless_srv_faults_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "0x0004");
    v.f.tripped = 0x1000u;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_rail_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "TRIPPED 0x1000");
    v.f.tripped = 0u;
    v.f.flags = RCNODE_SF_IOMCU_LOST;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_iomcu_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "IOMCU LOST");
    v.f.flags = 0u;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_iomcu_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "NONE");
    v.f.flags = RCNODE_SF_RAIL_BUSY;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_rail_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "RAIL STARTING");
}

TEST_CASE(a_stale_node_reads_dashes)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v = linked();
    v.fresh = false;
    v.link = SRV_LINK_QUIET;
    wireless_pane_set_srv(&v);
    const ui_setlist_custom_t *const rows[] = {
        &wireless_srv_link_row, &wireless_srv_iomcu_row,
        &wireless_srv_state_row, &wireless_srv_rail_row,
        &wireless_srv_vin_row, &wireless_srv_ports_row,
        &wireless_srv_faults_row,
    };
    char buf[48];
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        value(rows[i], buf, sizeof buf);
        CHECK_STR_EQ(buf, "--");
        CHECK(rows[i]->live);
    }
    CHECK_STR_EQ(wireless_srv_arm_row.locked(), TR(SNODE_LOCK_NO_STATE));
}

TEST_CASE(the_word_names_what_is_live_first)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    char buf[64];
    gfx_color_t ink;
    srv_view_t v = linked();
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(wireless_srv_state(buf, sizeof buf, &ink), "LINKED");
    CHECK(ink == UI_OK);
    v.f.port_on = 0x0002u;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink),
                 TR(SNODE_ST_PORTS_ON));
    /* A closed switch with no rail behind it: amber as in the band, no
     * bolt. */
    CHECK(ink == UI_WARN);
    CHECK(!wireless_srv_word_on(&v));
    /* The rail on its way is amber, by the flag and by the power state. */
    v.f.flags |= RCNODE_SF_RAIL_BUSY;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink),
                 TR(SNODE_RAIL_STARTING));
    CHECK(ink == UI_WARN);
    CHECK(!wireless_srv_word_on(&v));
    v.f.flags |= RCNODE_SF_RAIL;
    v.pw_fresh = true;
    v.pw.state = 3u;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink),
                 TR(SNODE_RAIL_STARTING));
    CHECK(ink == UI_WARN);
    v.pw.state = LINK_PW_STATE_RUN;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink),
                 TR(SNODE_ST_RAIL_ON));
    CHECK(ink == UI_DANGER);
    CHECK(wireless_srv_word_on(&v));
    wireless_pane_set_srv(&v);
    CHECK(wireless_pane_on(WL_ENTRY_SRV));
    CHECK(!wireless_pane_on(WL_ENTRY_DIAL));
    v.f.arm = RCNODE_SRV_ARM_ASK;
    CHECK(!wireless_srv_word_on(&v));
    v.f.arm = RCNODE_SRV_ARMED;
    CHECK(wireless_srv_word_on(&v));
    CHECK(!wireless_srv_word_on(NULL));
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink), "ARMED");
    CHECK(ink == UI_DANGER);
    v = linked();
    v.link = SRV_LINK_TAKEN;        /* another central has the node */
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink), TR(SNODE_ST_TAKEN));
    CHECK(ink == UI_WARN);
    v = linked();
    v.f.panel = RCNODE_SRV_STOPPED;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink), "STOP");
    CHECK(ink == UI_WARN);
    v.f.panel = RCNODE_SRV_LOST;
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink),
                 "PANEL LOST");
    settings_set(SET_SNODE_EN, 0.0f);
    CHECK_STR_EQ(wireless_srv_state(buf, sizeof buf, &ink), TR(OFF));
    CHECK(!wireless_pane_on(WL_ENTRY_SRV));
}

TEST_CASE(every_state_word_fits_25_cells)
{
    fresh_hub();
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        for (int k = SRV_LINK_OFF; k <= SRV_LINK_TAKEN; ++k) {
            srv_view_t v = linked();
            v.link = (uint8_t)k;
            v.info_role = 255u;
            v.info_proto = 255u;
            v.info_board = 255u;
            char buf[64];
            gfx_color_t ink;
            (void)wireless_pane_srv_word(&v, buf, sizeof buf, &ink);
            CHECK(gfx_text_cells(buf) <= 25);
            v.f.flags |= RCNODE_SF_RAIL;
            (void)wireless_pane_srv_word(&v, buf, sizeof buf, &ink);
            CHECK(gfx_text_cells(buf) <= 25);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    char buf[8];
    CHECK_STR_EQ(wireless_pane_srv_word(NULL, buf, sizeof buf, NULL), TR(OFF));
    CHECK_STR_EQ(wireless_pane_srv_word(NULL, NULL, 0u, NULL), "");
}

TEST_CASE(arm_is_a_hold_and_safe_a_tap)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v = linked();
    wireless_pane_set_srv(&v);
    srv_cmd_t c;
    while (wireless_pane_take_srv(&c)) { }
    CHECK(wireless_srv_arm_row.held != NULL);
    CHECK(wireless_srv_arm_row.tap == NULL);
    CHECK_EQ(wireless_srv_arm_row.hold_hint, TX_HOLD_HINT_ARM);
    /* PAIR and FORGET arm nothing: a short press names what each does. */
    CHECK_EQ(wireless_srv_pair_row.hold_hint, TX_HOLD_HINT_SNODE_PAIR);
    CHECK_EQ(wireless_srv_forget_row.hold_hint, TX_HOLD_HINT_SNODE_FORGET);
    /* It arms: the output action's colours; pairing drives nothing. */
    CHECK(wireless_srv_arm_row.action);
    CHECK(!wireless_srv_pair_row.action && !wireless_srv_forget_row.action);
    CHECK(wireless_srv_arm_row.locked() == NULL);
    wireless_srv_arm_row.held();
    CHECK(wireless_pane_take_srv(&c));
    CHECK_EQ(c.kind, SRV_CMD_ARM);
    wireless_srv_safe_row.tap();
    CHECK(wireless_pane_take_srv(&c));
    CHECK_EQ(c.kind, SRV_CMD_SAFE);
    CHECK(!wireless_pane_take_srv(&c));
    v.stopped = true;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(wireless_srv_arm_row.locked(), TR(SNODE_LOCK_STOPPED));
    /* An OFF the node has not taken: the reason that outlasts the reset. */
    v.off_late = RCNODE_SPT_RAIL;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(wireless_srv_arm_row.locked(), TR(SNODE_LOCK_OFF_LATE));
    v.stopped = false;
    v.off_late = 0u;
    wireless_pane_set_srv(&v);
    CHECK(wireless_srv_arm_row.locked() == NULL);
    v.off_late = 0x0001u;            /* nothing else changed: drawn anew */
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(wireless_srv_arm_row.locked(), TR(SNODE_LOCK_OFF_LATE));
}

TEST_CASE(an_arm_refused_says_why_on_the_band)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v = linked();
    wireless_pane_set_srv(&v);
    v.arm_refused = 1u;
    v.arm_why = SRV_ARM_STOPPED;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ARM_STOPPED));
    v.arm_refused = 2u;
    v.arm_why = SRV_ARM_NO_NODE;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ARM_NO_NODE));
    CHECK(wireless_srv_view()->arm_refused == 2u);
    v.arm_refused = 3u;
    v.arm_why = SRV_ARM_OFF_LATE;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ARM_OFF_LATE));
}

TEST_CASE(the_node_s_arm_card_reads_confirm_on_the_node)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v = linked();
    v.f.flags = RCNODE_SF_IOMCU;   /* linked, not yet accepted */
    wireless_pane_set_srv(&v);
    char buf[64];
    gfx_color_t ink;
    value(&wireless_srv_link_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_LINK_FIRST));
    value(&wireless_srv_arm_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_ARM_HOLD));
    /* The ARM sent: the node's card waits for its hold. */
    ui_router_set_alert(NULL);
    v.f.arm = RCNODE_SRV_ARM_ASK;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ASK_ALERT));
    value(&wireless_srv_state_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_ASK_ROW));
    value(&wireless_srv_arm_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_ASK_ROW));
    CHECK_STR_EQ(wireless_pane_srv_word(&v, buf, sizeof buf, &ink), TR(SNODE_ASK));
    CHECK(ink == UI_WARN);
    /* ARM ASK is SAFE: no output live, so its loss is no error. */
    CHECK(!srv_node_frame_live(&v.f));
    /* Closed without the hold: the band says so. */
    v.f.arm = RCNODE_SRV_SAFE;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ASK_ENDED));
    /* Held on the node: the switch to ARMED, no such note. */
    ui_router_set_alert(NULL);
    v.f.arm = RCNODE_SRV_ARM_ASK;
    wireless_pane_set_srv(&v);
    v.f.arm = RCNODE_SRV_ARM_WAIT;
    v.f.flags = RCNODE_SF_IOMCU | RCNODE_SF_BEAT | RCNODE_SF_ACCEPTED;
    ui_router_set_alert(NULL);
    wireless_pane_set_srv(&v);
    CHECK(ui_router_alert() == NULL || ui_router_alert()[0] == '\0');
    value(&wireless_srv_link_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "LINKED, HB ON");
}

TEST_CASE(reset_keeps_the_bind)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:10 R");
    wireless_pane_reset(WL_ENTRY_SRV);
    CHECK(!settings_get_bool(SET_SNODE_EN));
    CHECK_STR_EQ(settings_text(SET_TEXT_SNODE_ADDR), "A0:B1:C2:7F:3A:10 R");
}

TEST_CASE(the_bond_rows_follow_the_pairing)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v;
    memset(&v, 0, sizeof v);
    char buf[48];
    wireless_pane_set_srv(&v);
    value(&wireless_srv_bond_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "--");
    CHECK(wireless_srv_pair_row.locked() != NULL);   /* no link */
    v.bond = SRVB_UNBONDED;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_bond_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_BOND_NOT));
    CHECK(wireless_srv_pair_row.locked() == NULL);
    CHECK_EQ(wireless_srv_pair_row.label_of(), TX_SNODE_ROW_PAIR);
    CHECK(wireless_srv_forget_row.locked() == NULL);
    /* The number: 123 456 with 24s left; SAME NUMBER, NOT THE SAME. */
    v.bond = SRVB_COMPARE;
    v.bond_num = 123456u;
    v.bond_secs = 24u;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_bond_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, "123 456  24s");
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_BOND_ALERT_CMP));
    CHECK_EQ(wireless_srv_pair_row.label_of(), TX_SNODE_ROW_SAME);
    CHECK(wireless_srv_forget_row.locked() != NULL);
    wl_row_t rows[WL_ENTRY_ROWS_MAX];
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_SRV, rows, WL_ENTRY_ROWS_MAX), 16);
    CHECK(rows[5].custom == &wireless_srv_not_same_row);
    CHECK(wireless_srv_not_same_row.stop);
    v.bond = SRVB_WAIT;
    wireless_pane_set_srv(&v);
    CHECK(ui_router_alert() == NULL);       /* compared: its alert goes */
    CHECK(wireless_srv_pair_row.locked() != NULL);
    v.bond = SRVB_BONDED;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_BOND_ALERT_OK));
    CHECK(ui_router_alert_is_success());
    /* Another cause's alert after the compare one stays. */
    v.bond = SRVB_COMPARE;
    wireless_pane_set_srv(&v);
    ui_router_set_alert("another alert");
    v.bond = SRVB_WAIT;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), "another alert");
    ui_router_set_alert(NULL);
    v.bond = SRVB_BONDED;
    wireless_pane_set_srv(&v);
    value(&wireless_srv_bond_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_BOND_ON));
    v.bond = SRVB_LOST;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_BOND_ALERT_LOST));
    v.bond = SRVB_FAILED;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_BOND_ALERT_FAIL));
    static const uint8_t k_rest[] = { SRVB_CHECKING, SRVB_PAIRING };
    for (size_t i = 0; i < sizeof k_rest; ++i) {
        v.bond = k_rest[i];
        wireless_pane_set_srv(&v);
        value(&wireless_srv_bond_row, buf, sizeof buf);
        CHECK(buf[0] != '\0' && strcmp(buf, "--") != 0);
    }
    value(&wireless_srv_pair_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_PAIR_HOLD));
    value(&wireless_srv_forget_row, buf, sizeof buf);
    CHECK_STR_EQ(buf, TR(SNODE_FORGET_HOLD));
    /* The holds and the tap queue their commands. */
    wireless_srv_pair_row.held();
    wireless_srv_forget_row.held();
    wireless_srv_not_same_row.tap();
    srv_cmd_t c;
    CHECK(wireless_pane_take_srv(&c));
    CHECK_EQ(c.kind, SRV_CMD_PAIR);
    CHECK(wireless_pane_take_srv(&c));
    CHECK_EQ(c.kind, SRV_CMD_FORGET);
    CHECK(wireless_pane_take_srv(&c));
    CHECK_EQ(c.kind, SRV_CMD_NOT_SAME);
}

/* While the controller holds the bond neither row takes a hold, and both
 * name SAFE NODE, with a frame too old to show as well. */
TEST_CASE(the_bond_stays_while_the_node_is_not_safe)
{
    fresh_hub();
    srv_view_t v = linked();
    v.bond = SRVB_BONDED;
    v.bond_held = true;
    v.f.arm = RCNODE_SRV_ARMED;
    for (int i = 0; i < 2; ++i) {
        v.fresh = i == 0;
        wireless_pane_set_srv(&v);
        CHECK_STR_EQ(wireless_srv_forget_row.locked(),
                     "NODE ARMED: SAFE NODE FIRST");
        CHECK_STR_EQ(wireless_srv_pair_row.locked(),
                     "NODE ARMED: SAFE NODE FIRST");
    }
    /* SAFE with the rail on: the OFF is what comes first. */
    v.fresh = true;
    v.f.arm = RCNODE_SRV_SAFE;
    v.f.flags |= RCNODE_SF_RAIL;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(wireless_srv_pair_row.locked(),
                 "NODE'S RAIL OR A PORT ON: ALL OFF FIRST");
    CHECK_STR_EQ(wireless_srv_bond_locked(), TR(SNODE_LOCK_RAIL));
    v.bond_held = false;
    wireless_pane_set_srv(&v);
    CHECK(wireless_srv_bond_locked() == NULL);
    CHECK(wireless_srv_forget_row.locked() == NULL);
    CHECK(wireless_srv_pair_row.locked() == NULL);
}

TEST_CASE(an_arm_refused_unbonded_names_the_pairing)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    srv_view_t v;
    memset(&v, 0, sizeof v);
    wireless_pane_set_srv(&v);
    v.arm_refused = 1u;
    v.arm_why = SRV_ARM_UNBONDED;
    wireless_pane_set_srv(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(SNODE_ARM_UNBONDED));
}

/** @brief The red pixels of @p r on the canvas.  @param r Panel coordinates.
 *  @return how many */
static int red_in(gfx_rect_t r)
{
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += s_fb[(size_t)y * W + (size_t)x] == UI_DANGER;
        }
    }
    return n;
}

/* WIRELESS' entry and SEARCH name the node's rail in red with the bolt while
 * it is on, and in another colour while the node is SAFE and off. */
TEST_CASE(the_entry_and_search_show_a_rail_that_is_on_in_red_with_the_bolt)
{
    fresh_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    for (int on = 0; on < 2; ++on) {
        srv_view_t v = linked();
        if (on != 0) {
            v.f.flags |= RCNODE_SF_RAIL;
        }
        wireless_pane_set_srv(&v);
        CHECK_EQ(wireless_srv_word_on(&v), on != 0);
        settings_screen_open_on(SET_CAT_WIRELESS, WL_ENTRY_SRV);
        ui_router_goto(SCREEN_SETUP);
        ui_router_render(&s_c, 0);
        gfx_rect_t r = settings_screen_entry_rect(WL_ENTRY_SRV);
        r.y = (int16_t)(r.y + UI_BAND_H);
        CHECK_EQ(red_in(r) > 40, on != 0);
        wireless_srv_scan_row.tap();
        CHECK_EQ(ui_router_current(), SCREEN_WL_SEARCH);
        ui_router_render(&s_c, 0);
        r = wl_search_part(WLS_PART_UNBIND);
        const gfx_rect_t col = { r.x, UI_BAND_H, r.w, r.y };
        CHECK_EQ(red_in(col) > 40, on != 0);
    }
}

int main(void)
{
    RUN(the_bond_rows_follow_the_pairing);
    RUN(the_bond_stays_while_the_node_is_not_safe);
    RUN(an_arm_refused_unbonded_names_the_pairing);
    RUN(the_entry_shows_its_rows_under_on);
    RUN(the_live_rows_read_the_frame);
    RUN(a_stale_node_reads_dashes);
    RUN(the_word_names_what_is_live_first);
    RUN(every_state_word_fits_25_cells);
    RUN(arm_is_a_hold_and_safe_a_tap);
    RUN(an_arm_refused_says_why_on_the_band);
    RUN(the_node_s_arm_card_reads_confirm_on_the_node);
    RUN(reset_keeps_the_bind);
    RUN(the_entry_and_search_show_a_rail_that_is_on_in_red_with_the_bolt);
    return test_summary("wireless_srv");
}
