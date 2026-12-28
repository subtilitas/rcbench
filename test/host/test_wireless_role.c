/**
 * @file
 * @brief NODE ROLE on the node entries of SETUP > WIRELESS (wireless_node.h):
 *         the row's value, its list of the roles the node's image runs, the
 *         band's reasons for a tap without a list, a pick refused while the
 *         role's entry has another node bound, the ROLE command queued, and the
 *         node's move to the role's entry once its INFO names the role, held
 *         while ARMED or an arm waits, and read from the view taken last.
 *
 * The failures this is about: a role offered that the node's image does
 * not run, a ROLE written while ARMED, a pick that overwrites the bind of
 * another entry, a node that restarts in its new role and stays bound to
 * the entry of the old one, and a move while ARMED.
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"

#include "devimg.h"
#include "wireless_ang.h"
#include "wireless_bal.h"
#include "wireless_node.h"
#include "../../shared/ui/wireless/wireless_node_test.h"

/** @brief The node's address. */
#define ADDR "A0:B1:C2:7F:3A:10 R"
/** @brief Another node's address. */
#define OTHER "A0:B1:C2:00:00:02 R"

/** @brief The band's status with the bench ARMED or SAFE. */
static void set_armed(bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof st);
    st.armed = armed;
    ui_router_set_status(&st);
}

/**
 * @brief A balance node bound and linked, its INFO naming @p role, its
 *        image running @p roles; the settings known when @p roles is not
 *        0 or @p cfg holds.
 */
static bal_view_t bal_node(uint8_t role, uint8_t roles, bool cfg)
{
    bal_view_t v;
    memset(&v, 0, sizeof v);
    v.link = role == RCNODE_ROLE_BALANCE ? BAL_LINK_UP : BAL_LINK_WRONG;
    snprintf(v.bound_addr, sizeof v.bound_addr, "%s", ADDR);
    snprintf(v.bound_name, sizeof v.bound_name, "rcbench-bal-3A10");
    v.have_cfg = cfg || roles != 0u;
    snprintf(v.node_name, sizeof v.node_name, "PROP-A");
    v.node_role = role;
    v.node_roles = roles;
    v.info_role = role;
    v.info_proto = RCNODE_PROTO;
    return v;
}

/** @brief The C6-Zero's two roles. */
#define C6_ROLES (DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER) \
                  | DEVIMG_ROLE_BIT(RCNODE_ROLE_BALANCE))

/** @brief Empty the balance entry's queue.  @return The commands taken. */
static int drain_bal(void)
{
    bal_cmd_t c;
    int n = 0;
    while (wireless_pane_take_bal(&c)) {
        ++n;
    }
    return n;
}

TEST_CASE(the_row_names_the_role_and_lists_the_roles_of_the_image)
{
    fresh_hub();
    const ui_setlist_custom_t *r = &wireless_bal_role_row;
    char out[64];
    /* No link: NOT LINKED, no list. */
    wireless_pane_set_bal(NULL);
    r->value_text(out, sizeof out);
    CHECK_STR_EQ(out, TR(PNODE_BAT_UNKNOWN));
    CHECK_EQ(r->choices(), 0);
    /* INFO without the node's settings: a node built before them. */
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, 0u, false);
    wireless_pane_set_bal(&v);
    r->value_text(out, sizeof out);
    CHECK_STR_EQ(out, TR(PNODE_CFG_OLD));
    CHECK_EQ(r->choices(), 0);
    /* The C6-Zero: POWER and BALANCE, BALANCE in force. */
    v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    r->value_text(out, sizeof out);
    CHECK_STR_EQ(out, TR(BNODE_ENTRY));
    CHECK_EQ(r->choices(), 2);
    CHECK_STR_EQ(r->choice(0), TR(PNODE_ENTRY));
    CHECK_STR_EQ(r->choice(1), TR(BNODE_ENTRY));
    CHECK_STR_EQ(r->choice(2), "");
    CHECK_EQ(r->chosen(), 1);
    CHECK(r->locked() == NULL);
    /* ARMED: locked, no list. */
    set_armed(true);
    CHECK(r->locked() != NULL);
    CHECK_EQ(r->choices(), 0);
    set_armed(false);
    CHECK_STR_EQ(wln_role_word(RCNODE_ROLE_ANGLE), TR(ANODE_ENTRY));
    CHECK_STR_EQ(wln_role_word(RCNODE_ROLE_SERVO), "?");
}

TEST_CASE(a_tap_without_a_list_says_why_on_the_band)
{
    fresh_hub();
    const ui_setlist_custom_t *r = &wireless_bal_role_row;
    wireless_pane_set_bal(NULL);
    r->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_UNLINKED));
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, 0u, false);
    wireless_pane_set_bal(&v);
    r->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(BNODE_CFG_NONE));
    /* The settings known, no image kind: OLD FIRMWARE. */
    v = bal_node(RCNODE_ROLE_BALANCE, 0u, true);
    wireless_pane_set_bal(&v);
    r->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_OLD));
    /* An image of one role. */
    v = bal_node(RCNODE_ROLE_BALANCE, DEVIMG_ROLE_BIT(RCNODE_ROLE_BALANCE),
                 true);
    wireless_pane_set_bal(&v);
    CHECK_EQ(r->choices(), 0);
    r->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(NODE_ROLE_ONE));
    set_armed(true);
    r->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_ARMED));
    set_armed(false);
    CHECK_EQ(drain_bal(), 0);
}

TEST_CASE(a_pick_queues_the_role_unless_its_entry_has_another_node)
{
    fresh_hub();
    const ui_setlist_custom_t *r = &wireless_bal_role_row;
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    (void)drain_bal();
    /* The role in force: nothing. */
    r->pick(1);
    CHECK_EQ(drain_bal(), 0);
    /* POWER NODE has another node bound: refused, its bind stays. */
    settings_set_text(SET_TEXT_PNODE_ADDR, OTHER);
    r->pick(0);
    CHECK_EQ(drain_bal(), 0);
    char want[128];
    snprintf(want, sizeof want, TR(NODE_ROLE_TAKEN), TR(PNODE_ENTRY));
    CHECK_STR_EQ(ui_router_alert(), want);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), OTHER);
    /* POWER NODE holds this node already, or none: the ROLE goes. */
    settings_set_text(SET_TEXT_PNODE_ADDR, ADDR);
    r->pick(0);
    bal_cmd_t c;
    CHECK(wireless_pane_take_bal(&c));
    CHECK_EQ(c.kind, RNODE_CMD_SETROLE);
    CHECK_EQ(c.arg, RCNODE_ROLE_POWER);
    CHECK(!wireless_pane_take_bal(&c));
    snprintf(want, sizeof want, TR(NODE_ROLE_SENT), TR(PNODE_ENTRY));
    CHECK_STR_EQ(ui_router_alert(), want);
    settings_set_text(SET_TEXT_PNODE_ADDR, "");
    r->pick(0);
    CHECK(wireless_pane_take_bal(&c));
    CHECK_EQ(c.kind, RNODE_CMD_SETROLE);
    /* Past the list: nothing. */
    r->pick(5);
    CHECK_EQ(drain_bal(), 0);
}

TEST_CASE(the_node_moves_to_the_entry_of_its_new_role)
{
    fresh_hub();
    settings_set(SET_BNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_BNODE_ADDR, ADDR);
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    wireless_bal_role_row.pick(0);
    CHECK_EQ(drain_bal(), 1);
    /* The node restarts: no link, then INFO names POWER on the address. */
    bal_view_t gone = v;
    gone.link = BAL_LINK_CONNECTING;
    gone.have_cfg = false;
    gone.node_role = 0u;
    gone.node_roles = 0u;
    wireless_pane_set_bal(&gone);
    wireless_pane_set_bal(&gone);
    CHECK_EQ(drain_bal(), 0);
    CHECK(!settings_get_bool(SET_PNODE_EN));
    /* ARMED: the move waits. */
    set_armed(true);
    bal_view_t moved = bal_node(RCNODE_ROLE_POWER, 0u, false);
    wireless_pane_set_bal(&moved);
    wireless_pane_set_bal(&moved);
    CHECK_EQ(drain_bal(), 0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), "");
    set_armed(false);
    wireless_pane_set_bal(&moved);
    bal_cmd_t c;
    CHECK(wireless_pane_take_bal(&c));
    CHECK_EQ(c.kind, RNODE_CMD_UNBIND);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), ADDR);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_NAME), "PROP-A");
    CHECK(settings_get_bool(SET_PNODE_EN));
    char want[128];
    snprintf(want, sizeof want, TR(NODE_ROLE_MOVED), TR(PNODE_ENTRY));
    CHECK_STR_EQ(ui_router_alert(), want);
    /* Once: the pick is spent. */
    wireless_pane_set_bal(&moved);
    CHECK_EQ(drain_bal(), 0);
}

TEST_CASE(another_bind_drops_the_pick_and_a_kept_role_moves_nothing)
{
    fresh_hub();
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    wireless_bal_role_row.pick(0);
    CHECK_EQ(drain_bal(), 1);
    /* The node keeps BALANCE (a pack on its XT60): nothing moves. */
    wireless_pane_set_bal(&v);
    wireless_pane_set_bal(&v);
    CHECK_EQ(drain_bal(), 0);
    /* Another node bound here: the pick is dropped, even when that node
     * names POWER. */
    bal_view_t w = bal_node(RCNODE_ROLE_POWER, 0u, false);
    snprintf(w.bound_addr, sizeof w.bound_addr, "%s", OTHER);
    wireless_pane_set_bal(&w);
    wireless_pane_set_bal(&w);
    CHECK_EQ(drain_bal(), 0);
    CHECK(!settings_get_bool(SET_PNODE_EN));
    /* POWER NODE took another node meanwhile: no move, the band says so. */
    fresh_hub();
    wireless_pane_set_bal(&v);
    wireless_bal_role_row.pick(0);
    CHECK_EQ(drain_bal(), 1);
    settings_set_text(SET_TEXT_PNODE_ADDR, OTHER);
    bal_view_t moved = bal_node(RCNODE_ROLE_POWER, 0u, false);
    wireless_pane_set_bal(&moved);
    wireless_pane_set_bal(&moved);
    CHECK_EQ(drain_bal(), 0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), OTHER);
    char want[128];
    snprintf(want, sizeof want, TR(NODE_ROLE_TAKEN), TR(PNODE_ENTRY));
    CHECK_STR_EQ(ui_router_alert(), want);
}

TEST_CASE(the_angle_entry_lists_power_first_for_the_c6_147)
{
    fresh_hub();
    ang_view_t v;
    memset(&v, 0, sizeof v);
    v.link = ANG_LINK_UP;
    snprintf(v.bound_addr, sizeof v.bound_addr, "%s", ADDR);
    v.have_cfg = true;
    v.node_role = RCNODE_ROLE_ANGLE;
    v.node_roles = DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE)
                   | DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER);
    v.info_role = RCNODE_ROLE_ANGLE;
    v.info_proto = RCNODE_PROTO;
    v.info_board = RCNODE_BOARD_C6147;
    wireless_pane_set_ang(&v);
    const ui_setlist_custom_t *r = &wireless_ang_role_row;
    CHECK_EQ(r->choices(), 2);
    CHECK_STR_EQ(r->choice(0), TR(PNODE_ENTRY));
    CHECK_STR_EQ(r->choice(1), TR(ANODE_ENTRY));
    CHECK_EQ(r->chosen(), 1);
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    r->pick(0);
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, RNODE_CMD_SETROLE);
    CHECK_EQ(c.arg, RCNODE_ROLE_POWER);
    /* The power node's entry offers the same row. */
    CHECK_EQ(wireless_pane_pnode_role_row.label, TX_NODE_ROW_ROLE);
    CHECK(wireless_pane_pnode_role_row.pick != NULL);
}

TEST_CASE(an_arm_waiting_holds_the_move_as_armed_does)
{
    fresh_hub();
    wln_live(false);
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    wireless_bal_role_row.pick(0);
    CHECK_EQ(drain_bal(), 1);
    /* The router reads SAFE, but the frame task has an arm waiting. */
    wln_live(true);
    bal_view_t moved = bal_node(RCNODE_ROLE_POWER, 0u, false);
    wireless_pane_set_bal(&moved);
    wireless_pane_set_bal(&moved);
    CHECK_EQ(drain_bal(), 0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), "");
    CHECK(!settings_get_bool(SET_PNODE_EN));
    wln_live(false);
    wireless_pane_set_bal(&moved);
    bal_cmd_t c;
    CHECK(wireless_pane_take_bal(&c));
    CHECK_EQ(c.kind, RNODE_CMD_UNBIND);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), ADDR);
}

TEST_CASE(a_new_address_in_the_view_drops_the_pick_before_any_move)
{
    fresh_hub();
    wln_live(false);
    bal_view_t v = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    wireless_pane_set_bal(&v);
    wireless_bal_role_row.pick(0);
    CHECK_EQ(drain_bal(), 1);
    /* The new role confirmed while ARMED: the move waits. */
    set_armed(true);
    bal_view_t moved = bal_node(RCNODE_ROLE_POWER, 0u, false);
    wireless_pane_set_bal(&moved);
    CHECK_EQ(drain_bal(), 0);
    /* SAFE again, and the same view brings another node bound: the move
     * reads that view, so the pick drops and nothing is unbound. */
    set_armed(false);
    bal_view_t w = bal_node(RCNODE_ROLE_BALANCE, C6_ROLES, true);
    snprintf(w.bound_addr, sizeof w.bound_addr, "%s", OTHER);
    wireless_pane_set_bal(&w);
    wireless_pane_set_bal(&w);
    CHECK_EQ(drain_bal(), 0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PNODE_ADDR), "");
    CHECK(!settings_get_bool(SET_PNODE_EN));
}

int main(void)
{
    RUN(the_row_names_the_role_and_lists_the_roles_of_the_image);
    RUN(a_tap_without_a_list_says_why_on_the_band);
    RUN(a_pick_queues_the_role_unless_its_entry_has_another_node);
    RUN(the_node_moves_to_the_entry_of_its_new_role);
    RUN(another_bind_drops_the_pick_and_a_kept_role_moves_nothing);
    RUN(the_angle_entry_lists_power_first_for_the_c6_147);
    RUN(an_arm_waiting_holds_the_move_as_armed_does);
    RUN(a_new_address_in_the_view_drops_the_pick_before_any_move);
    return test_summary("wireless_role");
}
