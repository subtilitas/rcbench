/**
 * @file
 * @brief SETUP > WIRELESS > POWER NODE's NODE NAME and INA228 ADDRESS
 *         (wireless_pnode.c), the node's own settings written over the link,
 *         and BOUND NODE showing the node's name.
 *
 * The failures this is about: a change asked while ARMED or without the
 * node's settings, a refusal the operator does not see, a name typed that
 * the node would refuse, a name that cannot be cleared from the panel, an
 * address step that leaves AUTO and 0x40 to 0x4F, and a bound node shown
 * by its address when it has a name.
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"
#include "band_status.h"

#include "node_cfg_link.h"
#include "rcnode.h"
#include "ui_textkey.h"
#include "../../shared/ui/controls/ui_textkey_test.h"

/** @brief A linked node with its settings known. */
static pnode_view_t linked(const char *name, uint8_t i228)
{
    pnode_view_t v;
    memset(&v, 0, sizeof v);
    v.link = PNODE_LINK_UP;
    snprintf(v.bound_addr, sizeof v.bound_addr, "7C:DF:A1:12:34:56 P");
    snprintf(v.bound_name, sizeof v.bound_name, "%s", name);
    v.have_info = true;
    v.have_cfg = true;
    snprintf(v.node_name, sizeof v.node_name, "%s", name);
    v.i228_set = i228;
    return v;
}

/** @brief Drop every queued command. */
static void drain(void)
{
    pnode_cmd_t c;
    while (wireless_pane_take_pnode(&c)) {
    }
}

TEST_CASE(the_rows_say_what_the_node_holds)
{
    fresh_hub();
    char val[32];
    pnode_view_t v;
    memset(&v, 0, sizeof v);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_BAT_UNKNOWN));
    v.have_info = true;             /* linked, a node built before CONFIG */
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_CFG_OLD));
    wireless_pane_pnode_addr_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_CFG_OLD));
    v = linked("XT90 MAIN", RCNODE_I228_AUTO);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, "XT90 MAIN");
    wireless_pane_pnode_addr_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_ADDR_AUTO));
    v.i228_set = 0x4Fu;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, "0x4F");
    /* BOUND NODE shows the name, not the address. */
    wireless_pane_pnode_bind_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, "XT90 MAIN");
}

TEST_CASE(address_steps_go_auto_0x40_to_0x4f_and_around)
{
    CHECK_EQ(wireless_pane_pnode_addr_next(RCNODE_I228_AUTO, 1), 0x40u);
    CHECK_EQ(wireless_pane_pnode_addr_next(0x40u, 1), 0x41u);
    CHECK_EQ(wireless_pane_pnode_addr_next(0x4Fu, 1), RCNODE_I228_AUTO);
    CHECK_EQ(wireless_pane_pnode_addr_next(RCNODE_I228_AUTO, -1), 0x4Fu);
    CHECK_EQ(wireless_pane_pnode_addr_next(0x40u, -1), RCNODE_I228_AUTO);
    CHECK_EQ(wireless_pane_pnode_addr_next(0x77u, 1), 0x40u);
    uint8_t a = RCNODE_I228_AUTO;
    for (int i = 0; i < 17; ++i) {
        a = wireless_pane_pnode_addr_next(a, 1);
        CHECK(rcnode_i228_ok(a));
    }
    CHECK_EQ(a, RCNODE_I228_AUTO);
}

TEST_CASE(an_address_step_queues_the_write_while_safe)
{
    fresh_hub();
    drain();
    set_armed(false);
    pnode_view_t v = linked("N", 0x45u);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.step(1);
    pnode_cmd_t c;
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.kind, PNODE_CMD_I228);
    CHECK_EQ(c.arg, 0x46u);
    CHECK(!wireless_pane_take_pnode(&c));
    CHECK(wireless_pane_pnode_addr_row.locked() == NULL);
}

TEST_CASE(two_quick_steps_go_two_addresses_on_until_the_echo)
{
    fresh_hub();
    drain();
    set_armed(false);
    wireless_pane_set_pnode(NULL);
    pnode_view_t v = linked("N", 0x45u);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.step(1);
    wireless_pane_pnode_addr_row.step(1);   /* before the node's CONFIG */
    pnode_cmd_t c;
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.arg, 0x46u);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.arg, 0x47u);
    /* The first echo: 0x46.  A step now goes from the node's answer. */
    v.i228_set = 0x46u;
    wireless_pane_set_pnode(&v);
    v.i228_set = 0x47u;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.step(-1);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.arg, 0x46u);
}

TEST_CASE(a_refused_request_or_a_dropped_write_shows_on_the_band)
{
    fresh_hub();
    pnode_view_t v = linked("N", 0u);
    wireless_pane_set_pnode(&v);
    v.cfg_req_no = 1u;
    v.cfg_req_why = NCL_REQ_UNKNOWN;
    v.have_cfg = false;               /* the link dropped before the write */
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_NONE));
    v.cfg_req_no = 2u;
    v.cfg_req_why = NCL_REQ_ARMED;
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_ARMED));
    const uint32_t n0 = ui_router_alert_number();
    v.cfg_dropped = 1u;
    wireless_pane_set_pnode(&v);
    CHECK(ui_router_alert_number() != n0);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_DROPPED));
}

TEST_CASE(no_change_while_armed_or_without_the_settings)
{
    fresh_hub();
    drain();
    pnode_view_t v = linked("N", 0x45u);
    wireless_pane_set_pnode(&v);
    set_armed(true);
    const uint32_t n0 = ui_router_alert_number();
    wireless_pane_pnode_addr_row.step(1);
    wireless_pane_pnode_name_row.tap();
    pnode_cmd_t c;
    CHECK(!wireless_pane_take_pnode(&c));
    CHECK(ui_router_alert_number() != n0);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_ARMED));
    CHECK(!settings_screen_textkey()->open);
    CHECK_STR_EQ(wireless_pane_pnode_name_row.locked(), TR(MO_SET_SAFE_ONLY));
    set_armed(false);
    v.have_cfg = false;               /* an older node */
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.step(1);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_NONE));
    v.have_info = false;              /* not linked */
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.tap();
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_UNLINKED));
    CHECK(!wireless_pane_take_pnode(&c));
}

TEST_CASE(a_refused_setting_says_so_on_the_band_once)
{
    fresh_hub();
    pnode_view_t v = linked("N", 0u);
    wireless_pane_set_pnode(&v);
    const uint32_t n0 = ui_router_alert_number();
    v.cfg_refused = 1u;
    wireless_pane_set_pnode(&v);
    CHECK(ui_router_alert_number() != n0);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_CFG_REFUSED));
    const uint32_t n1 = ui_router_alert_number();
    wireless_pane_set_pnode(&v);
    CHECK_EQ(ui_router_alert_number(), n1);
}

/** @brief Tap a key of the open keyboard. */
static void key(int k)
{
    const gfx_rect_t r = ui_textkey_key_rect(settings_screen_textkey(), k);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

TEST_CASE(name_opens_the_keyboard_and_ok_queues_it_even_empty)
{
    fresh_hub();
    drain();
    set_armed(false);
    open_wireless(SET_PNODE_EN);
    pnode_view_t v = linked("XT90 MAIN", 0u);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.tap();
    const ui_textkey_t *k = settings_screen_textkey();
    CHECK(k->open);
    CHECK_EQ(k->max_len, (int)RCNODE_UNAME_MAX);
    CHECK_STR_EQ(k->text, "XT90 MAIN");
    key(UI_TK_OK);
    pnode_cmd_t c;
    memset(&c, 0, sizeof c);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.kind, PNODE_CMD_NAME);
    CHECK_STR_EQ(c.text, "XT90 MAIN");
    CHECK(rcnode_uname_ok(c.text));
    /* CLR, OK: "" clears the node's name. */
    wireless_pane_pnode_name_row.tap();
    key(UI_TK_CLR);
    key(UI_TK_OK);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_STR_EQ(c.text, "");
    /* A node without its own name starts the keyboard empty, not on
     * "rcbench-pwr-3456", which the node would refuse. */
    v = linked("rcbench-pwr-3456", 0u);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_name_row.tap();
    CHECK_STR_EQ(settings_screen_textkey()->text, "");
    key(UI_TK_CANCEL);
    CHECK(!wireless_pane_take_pnode(&c));
}

TEST_CASE(every_key_of_the_name_keyboard_types_a_node_name)
{
    ui_textkey_t k;
    memset(&k, 0, sizeof k);
    ui_textkey_open_node_name(&k, gfx_rect_make(0, 0, 1024, 540), "T", "");
    for (int i = 0; i < UI_TEXTKEY_CHARS; ++i) {
        const char *l = ui_textkey_key_label(&k, i);
        if (l[0] != '\0' && l[1] == '\0') {
            const char one[2] = { l[0], '\0' };
            if (!rcnode_uname_ok(one)) {
                T_FAIL("key %d types '%c', which a node refuses", i, l[0]);
            }
        }
    }
}

/* NODE RANGE: OLD FIRMWARE for a node that keeps no choice, its choice
 * else; steps cycle AUTO, FINE, COARSE and queue the write while SAFE; a
 * step on an older node says so on the band and queues nothing. */
TEST_CASE(the_range_row_shows_and_steps_the_nodes_choice)
{
    fresh_hub();
    drain();
    set_armed(false);
    char val[32];
    pnode_view_t v = linked("N", RCNODE_I228_AUTO);
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_range_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_CFG_OLD));
    const uint32_t n0 = ui_router_alert_number();
    wireless_pane_pnode_range_row.step(1);
    CHECK(ui_router_alert_number() != n0);
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_RANGE_NONE));
    pnode_cmd_t c;
    CHECK(!wireless_pane_take_pnode(&c));
    v.range_known = true;
    v.range_set = RCNODE_RANGE_AUTO;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_range_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_ADDR_AUTO));
    wireless_pane_pnode_range_row.step(1);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.kind, PNODE_CMD_RANGE);
    CHECK_EQ(c.arg, RCNODE_RANGE_FINE);
    v.range_set = RCNODE_RANGE_FINE;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_range_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_RANGE_FINE));
    v.range_set = RCNODE_RANGE_COARSE;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_range_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_RANGE_COARSE));
    CHECK_EQ(wireless_pane_pnode_range_next(RCNODE_RANGE_AUTO, 1),
             RCNODE_RANGE_FINE);
    CHECK_EQ(wireless_pane_pnode_range_next(RCNODE_RANGE_COARSE, 1),
             RCNODE_RANGE_AUTO);
    CHECK_EQ(wireless_pane_pnode_range_next(RCNODE_RANGE_AUTO, -1),
             RCNODE_RANGE_COARSE);
    CHECK_EQ(wireless_pane_pnode_range_next(9u, 1), RCNODE_RANGE_FINE);
    /* ARMED: locked, nothing queued. */
    set_armed(true);
    CHECK(wireless_pane_pnode_range_row.locked() != NULL);
    wireless_pane_pnode_range_row.step(1);
    CHECK(!wireless_pane_take_pnode(&c));
    set_armed(false);
}

/* INFO names the default the node measures with and CONFIG AUTO: neither is
 * the node's setting, so neither is shown.  One step writes AUTO, which a node
 * with one INA228 needs. */
TEST_CASE(a_setting_the_node_cannot_read_shows_so_and_a_step_gives_auto)
{
    fresh_hub();
    drain();
    set_armed(false);
    char val[32];
    pnode_cmd_t c;
    for (int dir = -1; dir <= 1; dir += 2) {
        pnode_view_t v = linked("N", RCNODE_I228_AUTO);
        v.link = PNODE_LINK_UNREAD;
        v.addr_unread = true;
        v.shunt_unread = dir > 0;
        v.i228_addr = 0x40u;
        v.shunt_uohm = RCNODE_SHUNT_DEF_UOHM;
        v.fs_ma = 204800u;
        wireless_pane_set_pnode(&v);
        wireless_pane_pnode_addr_row.value_text(val, sizeof val);
        CHECK_STR_EQ(val, TR(PNODE_I228_UNREAD));
        wireless_pane_pnode_i228_row.value_text(val, sizeof val);
        CHECK_STR_EQ(val, dir > 0 ? TR(PNODE_I228_UNREAD)
                                  : TR(PNODE_I228_NO_ADDR));
        wireless_pane_pnode_addr_row.step(dir);
        CHECK(wireless_pane_take_pnode(&c));
        CHECK_EQ(c.kind, PNODE_CMD_I228);
        CHECK_EQ(c.arg, RCNODE_I228_AUTO);
        /* A second step before the echo goes on from it, a reading of the
         * battery between the two included: CONFIG's AUTO is no echo. */
        v.vbat_mv = 3900u;
        wireless_pane_set_pnode(&v);
        wireless_pane_pnode_addr_row.step(dir);
        CHECK(wireless_pane_take_pnode(&c));
        CHECK_EQ(c.arg, dir > 0 ? 0x40u : 0x4Fu);
        v = linked("N", c.arg);
        wireless_pane_set_pnode(&v);
    }
}

/* The shunt alone is lost: the address the node holds shows and steps on. */
TEST_CASE(a_lost_shunt_hides_no_address_and_a_step_goes_on_from_it)
{
    fresh_hub();
    drain();
    set_armed(false);
    char val[32];
    pnode_cmd_t c;
    pnode_view_t v = linked("N", 0x45u);
    v.link = PNODE_LINK_UNREAD;
    v.shunt_unread = true;
    v.i228_addr = 0x45u;
    v.shunt_uohm = RCNODE_SHUNT_DEF_UOHM;
    v.fs_ma = 204800u;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_addr_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, "0x45");
    wireless_pane_pnode_i228_row.value_text(val, sizeof val);
    CHECK_STR_EQ(val, TR(PNODE_I228_NO_SHUNT));
    wireless_pane_pnode_addr_row.step(1);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.arg, 0x46u);
    /* The shunt back: the same view but for it is drawn again. */
    v.shunt_unread = false;
    wireless_pane_set_pnode(&v);
    wireless_pane_pnode_i228_row.value_text(val, sizeof val);
    CHECK(strncmp(val, "0x45, 200", 9) == 0);
}

/* ------------------------- BOARD, VOLTAGE FACTOR, CURRENT DIRECTION */

/** @brief A linked node with the MATEK's values. */
static pnode_view_t boarded(void)
{
    pnode_view_t v = linked("N", 0x45u);
    v.shunt_uohm = 200u;
    v.front_known = true;
    v.factor = 1000u;
    return v;
}

/** @brief A row's value. */
static const char *value_of(const ui_setlist_custom_t *row)
{
    static char t[32];
    row->value_text(t, sizeof t);
    return t;
}

#define BOARD (&wireless_pane_pnode_board_row)
#define FACTOR (&wireless_pane_pnode_factor_row)
#define DIR (&wireless_pane_pnode_dir_row)

/* One pick: NODE SHUNT, the factor and the direction, a save asked, and the
 * row on XT90 from the pick to the node's echo and after it. */
TEST_CASE(xt90_picked_once_sets_all_three_values)
{
    fresh_hub();
    drain();
    set_armed(false);
    wireless_pane_set_pnode(NULL);
    settings_set(SET_PNODE_UOHM, 200.0f);
    pnode_view_t v = boarded();
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(value_of(BOARD), "MATEK");
    CHECK_STR_EQ(value_of(FACTOR), "1.000");
    CHECK_STR_EQ(value_of(DIR), TR(I228_DIR_NORMAL));
    CHECK_EQ(BOARD->choices(), 3);
    CHECK_EQ(BOARD->chosen(), 0);
    CHECK_STR_EQ(BOARD->choice(1), "XT90");
    settings_cancel_save();
    BOARD->pick(1);
    CHECK_EQ(settings_get_int(SET_PNODE_UOHM), 500);
    CHECK(settings_save_asked());
    pnode_cmd_t c;
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.kind, PNODE_CMD_FRONT);
    CHECK_EQ(c.num, 4030u);
    CHECK_EQ(c.arg, 1u);
    CHECK(!wireless_pane_take_pnode(&c));
    CHECK_STR_EQ(value_of(BOARD), "XT90");
    CHECK_STR_EQ(value_of(FACTOR), "4.030");
    CHECK_STR_EQ(value_of(DIR), TR(I228_DIR_REV));
    v.factor = 4030u;                       /* one half echoed */
    v.reversed = true;
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(value_of(BOARD), "XT90");
    v.shunt_uohm = 500u;
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(value_of(BOARD), "XT90");
    /* A change on the node's own SETUP shows from here on. */
    v.reversed = false;
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(value_of(BOARD), TR(I228_BOARD_OWN));
    CHECK_STR_EQ(value_of(DIR), TR(I228_DIR_NORMAL));
}

/* OWN VALUES writes nothing; the direction and the factor go out one at a
 * time with the other one kept, also before the echo. */
TEST_CASE(own_values_change_one_at_a_time_and_own_itself_writes_nothing)
{
    fresh_hub();
    drain();
    set_armed(false);
    wireless_pane_set_pnode(NULL);
    settings_set(SET_PNODE_UOHM, 200.0f);
    pnode_view_t v = boarded();
    wireless_pane_set_pnode(&v);
    BOARD->pick(2);
    pnode_cmd_t c;
    CHECK(!wireless_pane_take_pnode(&c));
    CHECK_STR_EQ(value_of(BOARD), "MATEK");
    CHECK_EQ(DIR->choices(), 2);
    CHECK_EQ(DIR->chosen(), 0);
    CHECK_STR_EQ(DIR->choice(1), TR(I228_DIR_REV));
    DIR->pick(1);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.num, 1000u);
    CHECK_EQ(c.arg, 1u);
    CHECK_STR_EQ(value_of(BOARD), TR(I228_BOARD_OWN));
    /* The keypad: 4.03 typed and OK. */
    open_category(SET_CAT_WIRELESS);
    FACTOR->tap();
    const ui_keypad_t *k = settings_screen_keypad();
    CHECK(k->open);
    CHECK_EQ(settings_screen_keypad_setting(), -1);
    CHECK_EQ(k->decimals, 3);
    CHECK_NEAR(k->min, 1.0, 1e-6);
    CHECK_NEAR(k->max, 10.0, 1e-6);
    static const ui_key_t k_type[] = { UI_KEY_4, UI_KEY_DOT, UI_KEY_0,
                                       UI_KEY_3, UI_KEY_OK };
    for (size_t i = 0u; i < sizeof k_type / sizeof k_type[0]; ++i) {
        const gfx_rect_t r = ui_keypad_key_rect(k, k_type[i]);
        tap(r.x + r.w / 2, r.y + r.h / 2 + UI_BAND_H);
    }
    CHECK(!k->open);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_EQ(c.kind, PNODE_CMD_FRONT);
    CHECK_EQ(c.num, 4030u);
    CHECK_EQ(c.arg, 1u);                    /* the direction asked before */
    CHECK_EQ(settings_get_int(SET_PNODE_UOHM), 200);
    /* A refusal ends the wait: the node's own values again. */
    v.cfg_refused = 1u;
    wireless_pane_set_pnode(&v);
    CHECK_STR_EQ(value_of(BOARD), "MATEK");
    CHECK_STR_EQ(value_of(FACTOR), "1.000");
}

/* What the rows say and what a tap does without the node's values: not
 * linked, asked and not answered, a node built before them, one that cannot
 * read its own, and ARMED. */
TEST_CASE(the_board_rows_name_what_is_missing_and_write_nothing)
{
    fresh_hub();
    drain();
    set_armed(false);
    wireless_pane_set_pnode(NULL);
    pnode_cmd_t c;
    static const ui_setlist_custom_t *const k_rows[3] = { BOARD, FACTOR, DIR };
    pnode_view_t none;
    memset(&none, 0, sizeof none);
    pnode_view_t info = none;               /* INFO alone: before CONFIG */
    info.have_info = true;
    pnode_view_t wait = boarded();
    wait.front_known = false;
    pnode_view_t old = wait;
    old.front_old = true;
    pnode_view_t bad = boarded();
    bad.factor = RCNODE_FACTOR_NONE;
    const struct { const pnode_view_t *v; const char *val; const char *band; }
    k[] = {
        { &none, TR(PNODE_BAT_UNKNOWN), TR(PNODE_CFG_UNLINKED) },
        { &info, TR(PNODE_FRONT_OLD), TR(PNODE_FRONT_NONE) },
        { &wait, TR(PNODE_FRONT_WAIT), TR(PNODE_FRONT_ASKED) },
        { &old, TR(PNODE_FRONT_OLD), TR(PNODE_FRONT_NONE) },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        wireless_pane_set_pnode(k[i].v);
        for (size_t j = 0u; j < 3u; ++j) {
            CHECK_STR_EQ(value_of(k_rows[j]), k[i].val);
            CHECK(k_rows[j]->choices == NULL || k_rows[j]->choices() == 0);
            ui_router_set_alert("");
            k_rows[j]->tap();
            CHECK_STR_EQ(ui_router_alert(), k[i].band);
        }
        CHECK(!wireless_pane_take_pnode(&c));
    }
    wireless_pane_set_pnode(&bad);
    CHECK_STR_EQ(value_of(BOARD), TR(PNODE_I228_UNREAD));
    CHECK_STR_EQ(value_of(&wireless_pane_pnode_i228_row),
                 TR(PNODE_I228_NO_FACTOR));
    CHECK_EQ(BOARD->chosen(), -1);
    CHECK_EQ(DIR->choices(), 0);            /* no factor to send with it */
    DIR->tap();
    CHECK_STR_EQ(ui_router_alert(), TR(PNODE_FRONT_FIRST));
    CHECK_EQ(BOARD->choices(), 3);          /* a board sets it */
    BOARD->pick(1);
    CHECK(wireless_pane_take_pnode(&c));
    CHECK_STR_EQ(value_of(BOARD), "XT90");
    /* A shunt that cannot be read: INFO's 200 is no board's. */
    wireless_pane_set_pnode(NULL);
    pnode_view_t ns = boarded();
    ns.shunt_unread = true;
    wireless_pane_set_pnode(&ns);
    CHECK_STR_EQ(value_of(BOARD), TR(PNODE_I228_NO_SHUNT));
    /* ARMED: the rows lock. */
    pnode_view_t v = boarded();
    wireless_pane_set_pnode(&v);
    set_armed(true);
    CHECK(BOARD->locked() != NULL);
    CHECK(FACTOR->locked() != NULL);
    CHECK_EQ(BOARD->choices(), 0);
    CHECK_EQ(DIR->choices(), 0);
    FACTOR->tap();
    CHECK(!settings_screen_keypad()->open);
    set_armed(false);
}

int main(void)
{
    RUN(the_rows_say_what_the_node_holds);
    RUN(address_steps_go_auto_0x40_to_0x4f_and_around);
    RUN(an_address_step_queues_the_write_while_safe);
    RUN(two_quick_steps_go_two_addresses_on_until_the_echo);
    RUN(a_refused_request_or_a_dropped_write_shows_on_the_band);
    RUN(no_change_while_armed_or_without_the_settings);
    RUN(a_refused_setting_says_so_on_the_band_once);
    RUN(name_opens_the_keyboard_and_ok_queues_it_even_empty);
    RUN(every_key_of_the_name_keyboard_types_a_node_name);
    RUN(the_range_row_shows_and_steps_the_nodes_choice);
    RUN(a_setting_the_node_cannot_read_shows_so_and_a_step_gives_auto);
    RUN(a_lost_shunt_hides_no_address_and_a_step_goes_on_from_it);
    RUN(xt90_picked_once_sets_all_three_values);
    RUN(own_values_change_one_at_a_time_and_own_itself_writes_nothing);
    RUN(the_board_rows_name_what_is_missing_and_write_nothing);
    return test_summary("wireless_pnode_cfg");
}
