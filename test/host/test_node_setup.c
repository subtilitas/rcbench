/**
 * @file
 * @brief The display node's boot splash and its own SETUP
 *         (firmware/node/main/screen/node_setup.c, node_setup_view.c).
 *
 * The failures this is about: a splash that ends early or late, a splash
 * that ends or loses SETUP when a panel links, a SETUP that closes when a
 * panel connects, a way into SETUP other than the splash's button, a row
 * that edits the wrong value or keeps its edit after BACK, a name the node
 * would refuse taken from its keyboard, a shunt out of range taken from
 * its keypad, an address offered that the scan did not find as an INA228,
 * a SETUP left open without a tap, BACK anywhere but the foot row's slot 0,
 * a control under 48px high, two controls on top of each other, a text
 * wider than its box in either language, and a frame that redraws without
 * a change.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "node_setup.h"
#include "node_setup_view.h"
#include "node_ui.h"

/** @brief The frame the render cases draw into. */
static gfx_color_t s_fb[320 * 240];

/** @brief A splash at 1000ms with the defaults. */
static void start(ns_t *s, uint8_t lang)
{
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    v.shunt = RCNODE_SHUNT_DEF_UOHM;
    const uint8_t fw[4] = { 0u, 23u, 17u, 0u };
    ns_init(s, &v, lang, fw, 1000u);
}

/** @brief Tap the middle of a target. */
static ns_act_t tap(ns_t *s, int t, uint32_t now)
{
    gfx_rect_t r;
    if (!ns_box(s, t, &r)) {
        T_FAIL("target %d has no box in mode %d", t, s->mode);
        return NS_ACT_NONE;
    }
    return ns_tap(s, r.x + r.w / 2, r.y + r.h / 2, now);
}

/** @brief SETUP opened from a fresh splash: page 1. */
static void open_setup(ns_t *s, uint8_t lang)
{
    start(s, lang);
    (void)tap(s, NS_T_SETUP, 2000u);
}

/** @brief The list page's slot that shows a row. */
static int slot_of(const ns_t *s, int row)
{
    for (int i = 0; i < 3; ++i) {
        if (ns_list_row(s, i) == row) {
            return NS_T_ROW0 + i;
        }
    }
    return -1;
}

/**
 * @brief Open a row from SETUP's page 1: PAGE until a page shows it, then
 *        tap it.
 * @param s The state.  @param row 0 to 3, NS_ROW_SCREEN, NS_ROW_LIGHT,
 *        NS_ROW_RANGE.
 * @return What the tap asked.
 */
static ns_act_t open_row(ns_t *s, int row)
{
    for (int k = 0; k < 3 && slot_of(s, row) < 0; ++k) {
        (void)tap(s, NS_T_PAGE, 3000u);
    }
    const int t = slot_of(s, row);
    if (t < 0) {
        T_FAIL("row %d is on no page", row);
        return NS_ACT_NONE;
    }
    return tap(s, t, 3000u);
}

/** @brief A keyboard key, the page changed first when it is not on show. */
static void key(ns_t *s, int k, uint32_t now)
{
    gfx_rect_t r;
    if (!ns_box(s, NS_T_KEY0 + k, &r)) {
        (void)tap(s, NS_T_KEY0 + NS_KB_PAGE, now);
    }
    (void)tap(s, NS_T_KEY0 + k, now);
}

/** @brief Type a text on the name keyboard. */
static void type(ns_t *s, const char *text, uint32_t now)
{
    for (const char *p = text; *p != '\0'; ++p) {
        int k = -1;
        if (*p == ' ') {
            k = NS_KB_SPACE;
        } else {
            for (int i = 0; i < NS_KB_CHARS; ++i) {
                if (i != NS_KB_DEL && ns_kb_label(s, i)[0] == *p) {
                    k = i;
                }
            }
        }
        if (k < 0) {
            T_FAIL("no key for '%c'", *p);
            return;
        }
        key(s, k, now);
    }
}

/** @brief Type digits on the keypad. */
static void digits(ns_t *s, const char *d, uint32_t now)
{
    for (const char *p = d; *p != '\0'; ++p) {
        (void)tap(s, NS_T_KEY0 + (*p - '0'), now);
    }
}

TEST_CASE(the_splash_ends_at_10s_and_not_before)
{
    ns_t s;
    start(&s, RCNODE_LANG_EN);
    CHECK_EQ(s.mode, NS_SPLASH);
    CHECK_EQ(ns_splash_left(&s, 1000u), 10000u);
    CHECK_EQ(ns_tick(&s, 10999u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SPLASH);
    CHECK_EQ(ns_splash_left(&s, 10999u), 1u);
    CHECK_EQ(ns_tick(&s, 11000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_METER);
    CHECK_EQ(ns_splash_left(&s, 11000u), 0u);
    /* The ms clock's wrap is no early end. */
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    ns_init(&s, &v, RCNODE_LANG_EN, NULL, 0xFFFFF000u);
    CHECK_EQ(ns_tick(&s, 0x00001000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SPLASH);
    CHECK_EQ(ns_tick(&s, 0xFFFFF000u + 10000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_METER);
}

/* A panel that links changes nothing on the splash: the button stays for
 * the whole 10s, and the only way into SETUP is that button. */
TEST_CASE(setup_opens_from_the_splash_button_alone_for_the_whole_10s)
{
    ns_t s;
    start(&s, RCNODE_LANG_EN);
    gfx_rect_t r;
    CHECK(ns_box(&s, NS_T_SETUP, &r));
    /* The last millisecond of the 10s still opens it. */
    CHECK_EQ(ns_tick(&s, 10999u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SPLASH);
    CHECK_EQ(ns_tap(&s, r.x + 5, r.y + 5, 10999u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_LIST);
    CHECK(ns_in_setup(&s));
    /* A tap beside the button does nothing. */
    start(&s, RCNODE_LANG_EN);
    CHECK_EQ(ns_tap(&s, 5, 5, 2000u), NS_ACT_NONE);
    CHECK_EQ(ns_tap(&s, r.x - 1, r.y, 2000u), NS_ACT_NONE);
    CHECK_EQ(ns_tap(&s, r.x, r.y + r.h, 2000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SPLASH);
    /* After the 10s the meter has no SETUP: no box, no tap in its place. */
    CHECK_EQ(ns_tick(&s, 11000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_METER);
    CHECK(!ns_box(&s, NS_T_SETUP, &r));
    for (int y = 0; y < 240; y += 4) {
        for (int x = 0; x < 320; x += 4) {
            CHECK_EQ(ns_tap(&s, x, y, 12000u), NS_ACT_NONE);
        }
    }
    CHECK_EQ(s.mode, NS_METER);
    CHECK(!ns_in_setup(&s));
    /* An open SETUP does not take the splash's 10s with it. */
    start(&s, RCNODE_LANG_EN);
    (void)tap(&s, NS_T_SETUP, 2000u);
    CHECK_EQ(ns_tick(&s, 30000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_LIST);
}

/* The functions take no link: SETUP stays open however long a panel or a
 * phone stays connected, and ends only on BACK, SAVE or 60s without a tap. */
TEST_CASE(setup_ends_after_60s_without_a_tap_and_a_link_changes_nothing)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    (void)open_row(&s, 3);                     /* SHUNT */
    CHECK_EQ(s.mode, NS_SHUNT);
    CHECK_EQ(ns_tick(&s, 3000u + NS_IDLE_MS - 1u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SHUNT);
    CHECK_EQ(ns_tick(&s, 3000u + NS_IDLE_MS), NS_ACT_LEAVE);
    CHECK_EQ(s.mode, NS_METER);
    /* A link while SETUP is open: no argument carries it, the screen stays. */
    open_setup(&s, RCNODE_LANG_EN);
    CHECK_EQ(ns_tick(&s, 2100u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_LIST);
    CHECK(ns_in_setup(&s));
    /* Every tap restarts the 60s. */
    (void)tap(&s, NS_T_PAGE, 50000u);
    CHECK_EQ(ns_tick(&s, 50000u + NS_IDLE_MS - 1u), NS_ACT_NONE);
    CHECK_EQ(ns_tick(&s, 50000u + NS_IDLE_MS), NS_ACT_LEAVE);
}

TEST_CASE(name_row_types_up_to_16_trims_and_back_keeps_the_old)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    CHECK_EQ(open_row(&s, 0), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_NAME);
    type(&s, " XT90 MAIN ", 3000u);
    CHECK_STR_EQ(s.text, " XT90 MAIN ");
    (void)tap(&s, NS_T_KEY0 + NS_KB_OK, 3000u);
    CHECK_EQ(s.mode, NS_LIST);
    CHECK_STR_EQ(s.edit.name, "XT90 MAIN");
    char v[32];
    ns_row_value(&s, 0, v, sizeof v);
    CHECK_STR_EQ(v, "XT90 MAIN");
    /* 17 keys type 16 characters. */
    (void)open_row(&s, 0);
    key(&s, NS_KB_CLR, 3000u);
    type(&s, "0123456789ABCDEFG", 3000u);
    CHECK_STR_EQ(s.text, "0123456789ABCDEF");
    key(&s, NS_KB_DEL, 3000u);
    CHECK_STR_EQ(s.text, "0123456789ABCDE");
    type(&s, "-_.", 3000u);
    CHECK_STR_EQ(s.text, "0123456789ABCDE-");
    /* BACK keeps the name before and goes back to the page it came from. */
    (void)tap(&s, NS_T_KEY0 + NS_KB_BACK, 3000u);
    CHECK_STR_EQ(s.edit.name, "XT90 MAIN");
    CHECK_EQ(s.mode, NS_LIST);
    /* An empty name, or spaces alone, is no name. */
    (void)open_row(&s, 0);
    key(&s, NS_KB_CLR, 3000u);
    type(&s, "   ", 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KB_OK, 3000u);
    CHECK_STR_EQ(s.edit.name, "");
    ns_row_value(&s, 0, v, sizeof v);
    CHECK_STR_EQ(v, "NONE");
    /* Every character key types one rcnode_uname_ok() takes. */
    for (int k = 0; k < NS_KB_CHARS; ++k) {
        if (k != NS_KB_DEL) {
            char one[2] = { ns_kb_label(&s, k)[0], '\0' };
            CHECK(rcnode_uname_ok(one));
        }
    }
}

TEST_CASE(the_keyboard_has_two_pages_that_reach_every_character)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    (void)open_row(&s, 0);
    CHECK_EQ(s.kpage, 0u);
    CHECK_STR_EQ(ns_kb_label(&s, NS_KB_PAGE), "123");
    int seen[NS_KB_KEYS];
    memset(seen, 0, sizeof seen);
    for (int page = 0; page < 2; ++page) {
        for (int k = 0; k < NS_KB_KEYS; ++k) {
            gfx_rect_t r;
            if (ns_box(&s, NS_T_KEY0 + k, &r)) {
                ++seen[k];
            }
        }
        (void)tap(&s, NS_T_KEY0 + NS_KB_PAGE, 3000u);
    }
    CHECK_EQ(s.kpage, 0u);
    /* Each character, SPACE and CLR is on one page; DEL, BACK, the page
     * key and OK on both. */
    for (int k = 0; k < NS_KB_KEYS; ++k) {
        const bool foot = k == NS_KB_BACK || k == NS_KB_PAGE || k == NS_KB_OK;
        const bool both = foot || k == NS_KB_DEL;
        if (seen[k] != (both ? 2 : 1)) {
            T_FAIL("key %d is on %d pages", k, seen[k]);
        }
    }
    (void)tap(&s, NS_T_KEY0 + NS_KB_PAGE, 3000u);
    CHECK_STR_EQ(ns_kb_label(&s, NS_KB_PAGE), "ABC");
    /* The space key follows the language of the open keyboard. */
    s.lang = RCNODE_LANG_EN;
    CHECK_STR_EQ(ns_kb_label(&s, NS_KB_SPACE), "SPACE");
    s.lang = RCNODE_LANG_DE;
    CHECK_STR_EQ(ns_kb_label(&s, NS_KB_SPACE), "LEER");
    s.lang = RCNODE_LANG_EN;
    CHECK_STR_EQ(ns_kb_label(&s, NS_KB_SPACE), "SPACE");
    /* The text survives a page change. */
    (void)tap(&s, NS_T_KEY0 + NS_KB_PAGE, 3000u);
    type(&s, "A1", 3000u);
    CHECK_STR_EQ(s.text, "A1");
}

TEST_CASE(shunt_row_takes_50_to_10000_and_refuses_the_rest)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    (void)open_row(&s, 3);
    CHECK_EQ(s.mode, NS_SHUNT);
    CHECK_STR_EQ(s.num, "200");
    (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
    digits(&s, "49", 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(s.mode, NS_SHUNT);
    CHECK(s.refused);
    CHECK_EQ(s.edit.shunt, 200u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
    CHECK(!s.refused);
    digits(&s, "100001", 3000u);               /* 5 digits at most */
    CHECK_STR_EQ(s.num, "10000");
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(s.edit.shunt, 10000u);
    (void)open_row(&s, 3);
    (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
    digits(&s, "050", 3000u);                  /* no leading zero */
    CHECK_STR_EQ(s.num, "50");
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(s.edit.shunt, 50u);
    (void)open_row(&s, 3);
    (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);  /* empty: refused */
    CHECK(s.refused);
    (void)tap(&s, NS_T_KEY0 + NS_KP_BACK, 3000u);
    CHECK_EQ(s.edit.shunt, 50u);
    CHECK_EQ(s.mode, NS_LIST2);
    char v[32];
    ns_row_value(&s, 3, v, sizeof v);
    CHECK_STR_EQ(v, "50uΩ");
}

/** @brief A scan result with INA228s at 0x40 and 0x45, other parts at
 *         0x18 and 0x38. */
static nscan_t scan_result(void)
{
    nscan_t r;
    memset(&r, 0, sizeof r);
    r.done = true;
    const uint8_t a[] = { 0x18u, 0x38u, 0x40u, 0x45u };
    for (size_t i = 0; i < sizeof a; ++i) {
        r.answered[a[i] >> 3] = (uint8_t)(r.answered[a[i] >> 3] | (1u << (a[i] & 7u)));
    }
    r.ina228[0x40 >> 3] = (uint8_t)((1u << (0x40 & 7u)) | (1u << (0x45 & 7u)));
    r.n = 4u;
    r.n_ina228 = 2u;
    return r;
}

TEST_CASE(scan_row_asks_a_scan_and_shows_every_answer)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    char v[32];
    ns_row_value(&s, 1, v, sizeof v);
    CHECK_STR_EQ(v, "TAP TO SCAN");
    CHECK_EQ(open_row(&s, 1), NS_ACT_SCAN);
    CHECK_EQ(s.mode, NS_SCAN);
    const nscan_t r = scan_result();
    ns_scan_done(&s, &r);
    CHECK_EQ(ns_chips(&s), 4);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x18u);
    CHECK_EQ(ns_chip_addr(&s, 3), 0x45u);
    CHECK_EQ(ns_chip_addr(&s, 4), 0u);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SCAN);  /* AGAIN */
    CHECK_EQ(tap(&s, NS_T_LEFT, 3000u), NS_ACT_NONE);   /* BACK */
    CHECK_EQ(s.mode, NS_LIST3);
    ns_row_value(&s, 1, v, sizeof v);
    CHECK_STR_EQ(v, "4 FOUND");
    /* A bus with more answers than room shows 29 and "+N". */
    nscan_t many;
    memset(&many, 0, sizeof many);
    many.done = true;
    for (unsigned a = 0x08u; a < 0x08u + 40u; ++a) {
        many.answered[a >> 3] = (uint8_t)(many.answered[a >> 3] | (1u << (a & 7u)));
    }
    many.n = 40u;
    (void)open_row(&s, 1);
    ns_scan_done(&s, &many);
    CHECK_EQ(ns_chips(&s), NS_SCAN_CHIPS - 1);
    /* The chips are results: a tap on one does nothing, and the foot row's
     * BACK and AGAIN are the scan's only controls. */
    gfx_rect_t c0;
    CHECK(ns_box(&s, NS_T_CHIP0, &c0));
    CHECK(!ns_is_control(&s, NS_T_CHIP0));
    CHECK_EQ(ns_tap(&s, c0.x + 2, c0.y + 2, 4000u), NS_ACT_NONE);
    CHECK_EQ(s.mode, NS_SCAN);
}

TEST_CASE(address_row_offers_auto_and_the_ina228s_found)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    /* No scan yet: the choice asks one. */
    CHECK_EQ(open_row(&s, 2), NS_ACT_SCAN);
    CHECK_EQ(s.mode, NS_ADDR);
    const nscan_t r = scan_result();
    ns_scan_done(&s, &r);
    /* The two INA228s, not the codec or the touch controller. */
    CHECK_EQ(ns_chips(&s), 2);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x40u);
    CHECK_EQ(ns_chip_addr(&s, 1), 0x45u);
    (void)tap(&s, NS_T_CHIP0 + 1, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(s.edit.i228, 0x45u);
    char v[32];
    ns_row_value(&s, 2, v, sizeof v);
    CHECK_STR_EQ(v, "0x45");
    /* With a scan done, the choice opens without another. */
    CHECK_EQ(open_row(&s, 2), NS_ACT_NONE);
    (void)tap(&s, NS_T_AUTO, 3000u);
    CHECK_EQ(s.edit.i228, RCNODE_I228_AUTO);
    ns_row_value(&s, 2, v, sizeof v);
    CHECK_STR_EQ(v, "AUTO");
    /* A fixed address in force that the scan did not find stays on
     * offer, so it can be kept. */
    s.edit.i228 = 0x4Cu;
    (void)open_row(&s, 2);
    CHECK_EQ(ns_chips(&s), 3);
    CHECK_EQ(ns_chip_addr(&s, 2), 0x4Cu);
    (void)tap(&s, NS_T_LEFT, 3000u);           /* BACK */
    CHECK_EQ(s.edit.i228, 0x4Cu);
    CHECK_EQ(s.mode, NS_LIST2);
}

/** @brief A scan that found INA228s at 0x40 up to @p count addresses. */
static nscan_t wide_scan(unsigned count)
{
    nscan_t w = scan_result();
    memset(w.ina228, 0, sizeof w.ina228);
    for (unsigned a = 0x40u; a < 0x40u + count; ++a) {
        w.ina228[a >> 3] = (uint8_t)(w.ina228[a >> 3] | (1u << (a & 7u)));
    }
    w.n_ina228 = (uint8_t)count;
    return w;
}

TEST_CASE(every_found_address_stays_selectable_on_pages_of_12_chips)
{
    /* 16 INA228s, 0x40 to 0x4F: 12 on page 1, 4 on page 2, each reachable. */
    for (unsigned want = 0x40u; want < 0x50u; ++want) {
        ns_t s;
        open_setup(&s, RCNODE_LANG_EN);
        const nscan_t w = wide_scan(16u);
        s.scan = w;
        (void)open_row(&s, 2);
        CHECK_EQ(s.mode, NS_ADDR);
        CHECK_EQ(ns_addr_pages(&s), 2);
        gfx_rect_t pg;
        CHECK(ns_box(&s, NS_T_PAGE, &pg));
        CHECK_EQ(ns_chips(&s), NS_ADDR_CHIPS);
        if (want >= 0x40u + NS_ADDR_CHIPS) {
            (void)tap(&s, NS_T_PAGE, 3000u);
            CHECK_EQ(s.mode, NS_ADDR);
            CHECK_EQ(ns_chips(&s), 4);
        }
        int hit = -1;
        for (int i = 0; i < ns_chips(&s); ++i) {
            if (ns_chip_addr(&s, i) == want) {
                hit = i;
            }
        }
        CHECK(hit >= 0);
        if (hit >= 0) {
            (void)tap(&s, NS_T_CHIP0 + hit, 3000u);
            CHECK_EQ(s.mode, NS_LIST2);
            CHECK_EQ(s.edit.i228, want);
        }
    }
    /* PAGE goes round; opening the choice again starts on page 1. */
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    s.scan = wide_scan(16u);
    (void)open_row(&s, 2);
    (void)tap(&s, NS_T_PAGE, 3000u);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x4Cu);
    (void)tap(&s, NS_T_PAGE, 3000u);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x40u);
    (void)tap(&s, NS_T_PAGE, 3000u);
    (void)tap(&s, NS_T_LEFT, 3000u);
    (void)open_row(&s, 2);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x40u);
    /* 12 found and a fixed address the scan did not find: that one is the
     * 13th choice, on page 2. */
    open_setup(&s, RCNODE_LANG_EN);
    s.scan = wide_scan(12u);
    s.edit.i228 = 0x4Eu;
    (void)open_row(&s, 2);
    CHECK_EQ(ns_addr_pages(&s), 2);
    (void)tap(&s, NS_T_PAGE, 3000u);
    CHECK_EQ(ns_chips(&s), 1);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x4Eu);
    (void)tap(&s, NS_T_CHIP0, 3000u);
    CHECK_EQ(s.edit.i228, 0x4Eu);
    /* 12 choices or fewer: one page, no PAGE button, no target in its slot. */
    open_setup(&s, RCNODE_LANG_EN);
    s.scan = wide_scan(12u);
    (void)open_row(&s, 2);
    CHECK_EQ(ns_addr_pages(&s), 1);
    gfx_rect_t none;
    CHECK(!ns_box(&s, NS_T_PAGE, &none));
    CHECK_EQ(ns_chips(&s), 12);
    CHECK_EQ(ns_hit(&s, 160, 220), NS_T_NONE);
    /* A new scan that finds fewer keeps the page inside the choices. */
    s.scan = wide_scan(16u);
    s.mode = NS_ADDR;
    (void)tap(&s, NS_T_PAGE, 3000u);
    const nscan_t few = wide_scan(2u);
    ns_scan_done(&s, &few);
    CHECK_EQ(ns_chip_addr(&s, 0), 0x40u);
}

TEST_CASE(save_hands_the_edits_over_and_back_drops_them)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    (void)open_row(&s, 3);
    (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
    digits(&s, "500", 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SAVE);
    CHECK_EQ(s.mode, NS_METER);
    CHECK_EQ(s.edit.shunt, 500u);
    open_setup(&s, RCNODE_LANG_EN);
    CHECK_EQ(tap(&s, NS_T_LEFT, 3000u), NS_ACT_LEAVE);
    CHECK_EQ(s.mode, NS_METER);
}

TEST_CASE(three_pages_hold_the_seven_rows_and_page_cycles_them)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    static const int k_want[3][3] = {
        { 0, NS_ROW_SCREEN, NS_ROW_LIGHT },
        { 2, NS_ROW_RANGE, 3 },
        { 1, -1, -1 },
    };
    static const int k_mode[3] = { NS_LIST, NS_LIST2, NS_LIST3 };
    int shown[7] = { 0 };
    for (int page = 0; page < 3; ++page) {
        CHECK_EQ(s.mode, k_mode[page]);
        for (int slot = 0; slot < 3; ++slot) {
            const int row = ns_list_row(&s, slot);
            CHECK_EQ(row, k_want[page][slot]);
            gfx_rect_t r;
            CHECK_EQ(ns_box(&s, NS_T_ROW0 + slot, &r), row >= 0);
            if (row >= 0) {
                ++shown[row];
            }
        }
        (void)tap(&s, NS_T_PAGE, 3000u);
    }
    CHECK_EQ(s.mode, NS_LIST);             /* the third page's PAGE is 1 */
    for (int row = 0; row < 7; ++row) {
        CHECK_EQ(shown[row], 1);
    }
    CHECK_EQ(ns_list_row(&s, 3), -1);
    CHECK_EQ(ns_list_row(NULL, 0), -1);
    s.mode = NS_NAME;
    CHECK_EQ(ns_list_row(&s, 0), -1);
}

TEST_CASE(screen_and_light_pick_from_page_1_range_from_page_2_and_back_returns)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    CHECK_EQ(s.edit.screen, NST_SCREEN_VALUES);
    CHECK_EQ(s.edit.light, NST_LIGHT_OFF);
    gfx_rect_t r;
    CHECK(!ns_box(&s, NS_T_OPT0, &r));
    char v[32];
    ns_row_value(&s, NS_ROW_SCREEN, v, sizeof v);
    CHECK_STR_EQ(v, "VALUES");
    ns_row_value(&s, NS_ROW_LIGHT, v, sizeof v);
    CHECK_STR_EQ(v, "OFF");
    /* SCREEN: two values, the one in force marked; a tap takes one. */
    (void)open_row(&s, NS_ROW_SCREEN);
    CHECK_EQ(s.mode, NS_PICK);
    CHECK_EQ(ns_opts(&s), 2);
    CHECK_EQ(ns_opt_now(&s), (int)NST_SCREEN_VALUES);
    CHECK(!ns_box(&s, NS_T_OPT0 + 2, &r));
    CHECK_STR_EQ(ns_opt_label(&s, 1), "GRAPH");
    (void)tap(&s, NS_T_OPT0 + 1, 3000u);
    CHECK_EQ(s.mode, NS_LIST);
    CHECK_EQ(s.edit.screen, NST_SCREEN_GRAPH);
    /* LIGHT: three values; BACK keeps the value in force. */
    (void)open_row(&s, NS_ROW_LIGHT);
    CHECK_EQ(ns_opts(&s), 3);
    CHECK_STR_EQ(ns_opt_label(&s, 2), "TEMPERATURE");
    CHECK_STR_EQ(ns_opt_label(&s, 3), "");
    (void)tap(&s, NS_T_LEFT, 3000u);
    CHECK_EQ(s.mode, NS_LIST);
    CHECK_EQ(s.edit.light, NST_LIGHT_OFF);
    (void)open_row(&s, NS_ROW_LIGHT);
    (void)tap(&s, NS_T_OPT0 + 2, 3000u);
    CHECK_EQ(s.edit.light, NST_LIGHT_TEMP);
    ns_row_value(&s, NS_ROW_LIGHT, v, sizeof v);
    CHECK_STR_EQ(v, "TEMPERATURE");
    /* PAGE goes on with the edits kept; SAVE on any page hands them
     * over. */
    (void)tap(&s, NS_T_PAGE, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SAVE);
    CHECK_EQ(s.edit.screen, NST_SCREEN_GRAPH);
    CHECK_EQ(s.edit.light, NST_LIGHT_TEMP);
    /* BACK on page 1 drops them: NS_ACT_LEAVE. */
    open_setup(&s, RCNODE_LANG_DE);
    (void)open_row(&s, NS_ROW_SCREEN);
    CHECK_STR_EQ(ns_opt_label(&s, 0), "WERTE");
    (void)tap(&s, NS_T_OPT0 + 1, 3000u);
    CHECK_EQ(tap(&s, NS_T_LEFT, 3000u), NS_ACT_LEAVE);
    CHECK_EQ(s.mode, NS_METER);
    /* SAVE on page 3 saves. */
    open_setup(&s, RCNODE_LANG_EN);
    (void)tap(&s, NS_T_PAGE, 3000u);
    (void)tap(&s, NS_T_PAGE, 3000u);
    CHECK_EQ(s.mode, NS_LIST3);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SAVE);
}

/* INA228 RANGE, page 2's second row: AUTO, FINE and COARSE in
 * RCNODE_RANGE_*'s order, the value in force marked, BACK keeping it, SAVE
 * handing the pick over; a value no choice has shows as AUTO. */
TEST_CASE(range_picks_auto_fine_or_coarse_and_save_hands_it_over)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    CHECK_EQ(s.edit.range, RCNODE_RANGE_AUTO);
    char v[32];
    ns_row_value(&s, NS_ROW_RANGE, v, sizeof v);
    CHECK_STR_EQ(v, "AUTO");
    (void)open_row(&s, NS_ROW_RANGE);
    CHECK_EQ(s.mode, NS_PICK);
    CHECK_EQ(s.pick, NS_P2_RANGE);
    CHECK_EQ(ns_opts(&s), 3);
    CHECK_STR_EQ(ns_opt_label(&s, RCNODE_RANGE_AUTO), "AUTO");
    CHECK_STR_EQ(ns_opt_label(&s, RCNODE_RANGE_FINE), "FINE");
    CHECK_STR_EQ(ns_opt_label(&s, RCNODE_RANGE_COARSE), "COARSE");
    CHECK_STR_EQ(ns_opt_label(&s, 3), "");
    CHECK_EQ(ns_opt_now(&s), (int)RCNODE_RANGE_AUTO);
    /* BACK keeps AUTO and returns to page 2. */
    (void)tap(&s, NS_T_LEFT, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(s.edit.range, RCNODE_RANGE_AUTO);
    /* COARSE taken; the row shows it; SCREEN and LIGHT unchanged. */
    (void)open_row(&s, NS_ROW_RANGE);
    (void)tap(&s, NS_T_OPT0 + RCNODE_RANGE_COARSE, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(s.edit.range, RCNODE_RANGE_COARSE);
    CHECK_EQ(s.edit.screen, NST_SCREEN_VALUES);
    CHECK_EQ(s.edit.light, NST_LIGHT_OFF);
    ns_row_value(&s, NS_ROW_RANGE, v, sizeof v);
    CHECK_STR_EQ(v, "COARSE");
    (void)open_row(&s, NS_ROW_RANGE);
    CHECK_EQ(ns_opt_now(&s), (int)RCNODE_RANGE_COARSE);
    (void)tap(&s, NS_T_OPT0 + RCNODE_RANGE_FINE, 3000u);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SAVE);
    CHECK_EQ(s.edit.range, RCNODE_RANGE_FINE);
    /* German: the row's label, the choices stay English. */
    open_setup(&s, RCNODE_LANG_DE);
    CHECK_STR_EQ(ns_text(s.lang, NS_TX_INA_RANGE), "INA228-MESSBEREICH");
    (void)open_row(&s, NS_ROW_RANGE);
    CHECK_STR_EQ(ns_opt_label(&s, RCNODE_RANGE_FINE), "FINE");
    /* A value no choice has shows as AUTO. */
    s.edit.range = 7u;
    ns_row_value(&s, NS_ROW_RANGE, v, sizeof v);
    CHECK_STR_EQ(v, "AUTO");
}

TEST_CASE(a_page_and_its_choice_end_after_60s_without_a_tap)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    (void)tap(&s, NS_T_PAGE, 3000u);
    (void)tap(&s, NS_T_ROW0, 4000u);
    CHECK(ns_in_setup(&s));
    CHECK_EQ(ns_tick(&s, 4000u + NS_IDLE_MS - 1u), NS_ACT_NONE);
    CHECK_EQ(ns_tick(&s, 4000u + NS_IDLE_MS), NS_ACT_LEAVE);
    CHECK_EQ(s.mode, NS_METER);
}

/** @brief Whether a text fits a width at a face. */
static bool fits(const char *t, const gfx_font_t *f, int w)
{
    const int tw = gfx_text_width(f, t, 1);
    if (tw > w) {
        printf("      \"%s\" is %dpx in %dpx\n", t, tw, w);
        return false;
    }
    return true;
}

TEST_CASE(every_text_fits_its_box_in_both_languages)
{
    for (int lang = 0; lang < 2; ++lang) {
        ns_t s;
        open_setup(&s, (uint8_t)lang);
        /* Each row: its label and its widest value side by side. */
        static const int k_label[4] = { NS_TX_NAME, NS_TX_SCAN, NS_TX_ADDR,
                                        NS_TX_SHUNT };
        strcpy(s.edit.name, "0123456789ABCDEF");
        s.edit.shunt = 10000u;
        s.edit.i228 = 0x4Fu;
        for (int row = 0; row < 4; ++row) {
            char v[48];
            char both[96];
            ns_row_value(&s, row, v, sizeof v);
            (void)snprintf(both, sizeof both, "%s  %s",
                           ns_text(s.lang, k_label[row]), v);
            CHECK(fits(both, &gfx_font_10x20, 320 - 16));
        }
        char v[48];
        s.scan.done = false;
        ns_row_value(&s, 1, v, sizeof v);
        char both[96];
        (void)snprintf(both, sizeof both, "%s  %s", ns_text(s.lang, NS_TX_SCAN), v);
        CHECK(fits(both, &gfx_font_10x20, 320 - 16));
        /* The splash's lines, the band's titles, the messages. */
        CHECK(fits(ns_text(s.lang, NS_TX_ROLE), &gfx_font_10x20, 320));
        CHECK(fits(ns_text(s.lang, NS_TX_ROLE_ANGLE), &gfx_font_10x20, 320));
        CHECK(fits("FIRMWARE 255.255.255-rc255", &gfx_font_10x20, 320));
        (void)snprintf(both, sizeof both, "%s  %s", ns_text(s.lang, NS_TX_ADDR),
                       ns_text(s.lang, NS_TX_LEGEND));
        CHECK(fits(both, &gfx_font_10x20, 320 - 16));
        CHECK(fits(ns_text(s.lang, NS_TX_NO_ANSWER), &gfx_font_10x20, 320));
        CHECK(fits(ns_text(s.lang, NS_TX_NO_INA), &gfx_font_10x20, 320));
        CHECK(fits(ns_text(s.lang, NS_TX_SETUP), &gfx_font_20x36, 200));
        /* The foot row's buttons, 96px at 10 x 20. */
        static const int k_btn[6] = { NS_TX_BACK, NS_TX_SAVE, NS_TX_PAGE1,
                                      NS_TX_PAGE2, NS_TX_PAGE3, NS_TX_AGAIN };
        for (int k = 0; k < 6; ++k) {
            CHECK(fits(ns_text(s.lang, k_btn[k]), &gfx_font_10x20, 96 - 4));
        }
        /* The rows' labels and values: the screen and light rows, the
         * choice lists' values at 12 x 24 in 312px. */
        for (uint8_t sc = 0u; sc < NST_SCREEN_N; ++sc) {
            s.edit.screen = sc;
            ns_row_value(&s, NS_ROW_SCREEN, v, sizeof v);
            (void)snprintf(both, sizeof both, "%s  %s",
                           ns_text(s.lang, NS_TX_SCREEN), v);
            CHECK(fits(both, &gfx_font_10x20, 320 - 16));
        }
        for (uint8_t li = 0u; li < NST_LIGHT_N; ++li) {
            s.edit.light = li;
            ns_row_value(&s, NS_ROW_LIGHT, v, sizeof v);
            (void)snprintf(both, sizeof both, "%s  %s",
                           ns_text(s.lang, NS_TX_LIGHT), v);
            CHECK(fits(both, &gfx_font_10x20, 320 - 16));
            s.pick = NS_P2_LIGHT;
            CHECK(fits(ns_opt_label(&s, li), &gfx_font_12x24, 312 - 4));
        }
        for (uint8_t ra = 0u; ra < NS_OPTS; ++ra) {
            s.edit.range = ra;
            ns_row_value(&s, NS_ROW_RANGE, v, sizeof v);
            (void)snprintf(both, sizeof both, "%s  %s",
                           ns_text(s.lang, NS_TX_INA_RANGE), v);
            CHECK(fits(both, &gfx_font_10x20, 320 - 16));
            s.pick = NS_P2_RANGE;
            CHECK(fits(ns_opt_label(&s, ra), &gfx_font_12x24, 312 - 4));
        }
        CHECK(fits(ns_text(s.lang, NS_TX_INA_RANGE), &gfx_font_12x24, 320 - 16));
        s.edit.screen = 0u;
        s.edit.light = 0u;
        s.edit.range = 0u;
        s.pick = 0u;
        /* The keyboard's and the keypad's keys, on the page that has each. */
        (void)open_row(&s, 0);
        for (int page = 0; page < 2; ++page) {
            for (int k = 0; k < NS_KB_KEYS; ++k) {
                gfx_rect_t r;
                if (!ns_box(&s, NS_T_KEY0 + k, &r)) {
                    continue;
                }
                const bool word = k >= NS_KB_CHARS || k == NS_KB_DEL;
                CHECK(fits(ns_kb_label(&s, k), word ? &gfx_font_10x20
                                                    : &gfx_font_12x24, r.w - 2));
            }
            (void)tap(&s, NS_T_KEY0 + NS_KB_PAGE, 3000u);
        }
        CHECK(fits("0123456789ABCDEF", &gfx_font_12x24, 320 - 8 - 60));
        (void)tap(&s, NS_T_KEY0 + NS_KB_BACK, 3000u);
        (void)open_row(&s, 3);
        for (int k = 0; k < NS_KP_KEYS; ++k) {
            gfx_rect_t r;
            CHECK(ns_box(&s, NS_T_KEY0 + k, &r));
            CHECK(fits(ns_kp_label(&s, k), k <= 9 ? &gfx_font_20x36
                                                  : &gfx_font_10x20, r.w - 2));
        }
        (void)snprintf(both, sizeof both, "10000uΩ  %s",
                       ns_text(s.lang, NS_TX_RANGE));
        CHECK(fits(both, &gfx_font_12x24, 320 - 16));
    }
}

/** @brief Every screen of SETUP, as a state: the mode, its page and, for the
 *         choice list, its row. */
typedef struct {
    int mode;   /**< ns_mode_t */
    int pick;   /**< NS_P2_*, for NS_PICK */
    int kpage;  /**< the keyboard's page; the address choice's chip page */
} screen_t;

/** @brief Every screen with targets. */
static const screen_t k_screens[] = {
    { NS_SPLASH, 0, 0 }, { NS_LIST, 0, 0 }, { NS_LIST2, 0, 0 },
    { NS_LIST3, 0, 0 }, { NS_NAME, 0, 0 }, { NS_NAME, 0, 1 },
    { NS_SHUNT, 0, 0 }, { NS_SCAN, 0, 0 }, { NS_ADDR, 0, 0 }, { NS_ADDR, 0, 1 },
    { NS_PICK, NS_P2_SCREEN, 0 }, { NS_PICK, NS_P2_LIGHT, 0 },
    { NS_PICK, NS_P2_RANGE, 0 },
};

/** @brief A state on a screen of k_screens, with a full scan so the chips
 *         fill their rows. */
static void on_screen(ns_t *s, const screen_t *sc)
{
    open_setup(s, RCNODE_LANG_EN);
    s->scan = scan_result();
    s->mode = (uint8_t)sc->mode;
    s->pick = (uint8_t)sc->pick;
    s->kpage = (uint8_t)sc->kpage;
    s->apage = (uint8_t)(sc->mode == NS_ADDR ? sc->kpage : 0);
    if (sc->mode == NS_ADDR) {
        for (unsigned a = 0x40u; a < 0x50u; ++a) {
            s->scan.ina228[a >> 3] = (uint8_t)(s->scan.ina228[a >> 3]
                                               | (1u << (a & 7u)));
        }
        s->scan.n_ina228 = 16u;
    }
    if (sc->mode == NS_SCAN) {
        s->scan.n = 40u;
        for (unsigned a = 0x08u; a < 0x08u + 40u; ++a) {
            s->scan.answered[a >> 3] = (uint8_t)(s->scan.answered[a >> 3]
                                                 | (1u << (a & 7u)));
        }
    }
}

TEST_CASE(no_two_targets_overlap_and_every_box_is_on_the_screen)
{
    for (size_t m = 0; m < sizeof k_screens / sizeof k_screens[0]; ++m) {
        ns_t s;
        on_screen(&s, &k_screens[m]);
        for (int a = NS_T_SETUP; a < NS_T_END; ++a) {
            gfx_rect_t ra;
            if (!ns_box(&s, a, &ra) || !ns_is_control(&s, a)) {
                continue;
            }
            CHECK(ra.x >= 0 && ra.y >= 0 && ra.x + ra.w <= 320
                  && ra.y + ra.h <= 240);
            for (int b = a + 1; b < NS_T_END; ++b) {
                gfx_rect_t rb;
                if (ns_box(&s, b, &rb) && ns_is_control(&s, b)
                    && ra.x < rb.x + rb.w && rb.x < ra.x + ra.w
                    && ra.y < rb.y + rb.h && rb.y < ra.y + ra.h) {
                    T_FAIL("mode %d: targets %d and %d overlap", s.mode, a, b);
                }
            }
        }
    }
}

/* Every control is 48px high or more; the scan's chips are results. */
TEST_CASE(every_control_is_48px_high_or_more)
{
    int controls = 0;
    for (size_t m = 0; m < sizeof k_screens / sizeof k_screens[0]; ++m) {
        ns_t s;
        on_screen(&s, &k_screens[m]);
        for (int t = NS_T_SETUP; t < NS_T_END; ++t) {
            gfx_rect_t r;
            if (!ns_box(&s, t, &r) || !ns_is_control(&s, t)) {
                continue;
            }
            const int chips = ns_chips(&s);
            if (t >= NS_T_CHIP0 && t <= NS_T_CHIP_LAST && t - NS_T_CHIP0 >= chips) {
                continue;   /* no chip there */
            }
            ++controls;
            if (r.h < NUI_MIN_H) {
                T_FAIL("mode %d: target %d is %dpx high", s.mode, t, r.h);
            }
            if (r.w < 32) {
                T_FAIL("mode %d: target %d is %dpx wide", s.mode, t, r.w);
            }
        }
    }
    CHECK(controls > 60);
    /* The scan's chips are not targets: ns_hit() never returns one. */
    ns_t s;
    on_screen(&s, &k_screens[7]);
    gfx_rect_t c0;
    CHECK(ns_box(&s, NS_T_CHIP0, &c0));
    CHECK_EQ(ns_hit(&s, c0.x + 1, c0.y + 1), NS_T_NONE);
}

/* BACK is the foot row's slot 0, 96 x 48px at x 8, bottom edge y 236, on
 * every screen of SETUP; the splash has none. */
TEST_CASE(back_is_the_bottom_left_button_on_every_screen)
{
    const gfx_rect_t want = nui_foot_rect(0, NUI_FOOT_H);
    CHECK_EQ(want.x, 8);
    CHECK_EQ(want.y + want.h, 236);
    CHECK_EQ(want.w, 96);
    for (size_t m = 0; m < sizeof k_screens / sizeof k_screens[0]; ++m) {
        ns_t s;
        on_screen(&s, &k_screens[m]);
        gfx_rect_t r;
        int t = NS_T_LEFT;
        if (s.mode == NS_NAME) {
            t = NS_T_KEY0 + NS_KB_BACK;
        } else if (s.mode == NS_SHUNT) {
            t = NS_T_KEY0 + NS_KP_BACK;
        } else if (s.mode == NS_SPLASH) {
            CHECK(!ns_box(&s, NS_T_LEFT, &r));
            continue;
        }
        if (!ns_box(&s, t, &r)) {
            T_FAIL("mode %d has no BACK", s.mode);
            continue;
        }
        CHECK(r.x == want.x && r.y == want.y && r.w == want.w && r.h == want.h);
        /* Its label is BACK in the state's language. */
        const char *label = s.mode == NS_NAME ? ns_kb_label(&s, NS_KB_BACK)
                            : s.mode == NS_SHUNT ? ns_kp_label(&s, NS_KP_BACK)
                                                 : ns_text(s.lang, NS_TX_BACK);
        CHECK_STR_EQ(label, "BACK");
        /* No other control stands where BACK does. */
        for (int o = NS_T_SETUP; o < NS_T_END; ++o) {
            gfx_rect_t ro;
            if (o != t && ns_box(&s, o, &ro) && ns_is_control(&s, o)
                && r.x < ro.x + ro.w && ro.x < r.x + r.w
                && r.y < ro.y + ro.h && ro.y < r.y + r.h) {
                T_FAIL("mode %d: target %d is over BACK", s.mode, o);
            }
        }
    }
    ns_t s;
    open_setup(&s, RCNODE_LANG_DE);
    CHECK_STR_EQ(ns_text(s.lang, NS_TX_BACK), "ZURÜCK");
}

/* The foot row's slots 1 and 2 hold the page and SAVE on a list, AGAIN on
 * the scan and the address choice, OK on the keyboard and the keypad. */
/** @brief A key's word keeps 6px to both ends: the next smaller font takes
 *  over at one pixel less; the large fonts stay. */
TEST_CASE(a_keys_word_keeps_6px_to_its_ends)
{
    CHECK(nui_button_face("SPEICHERN", 102, &gfx_font_10x20) == &gfx_font_10x20);
    CHECK(nui_button_face("SPEICHERN", 101, &gfx_font_10x20) == &gfx_font_8x16);
    CHECK(nui_button_face("SPEICHERN", 84, &gfx_font_10x20) == &gfx_font_8x16);
    CHECK(nui_button_face("SPEICHERN", 83, &gfx_font_10x20) == &gfx_font_6x12);
    CHECK(nui_button_face("SPEICHERN", 83, &gfx_font_8x16) == &gfx_font_6x12);
    CHECK(nui_button_face("MENU", 20, &gfx_font_20x36) == &gfx_font_20x36);
}

TEST_CASE(the_foot_row_is_node_ui_s_for_every_screen)
{
    ns_t s;
    gfx_rect_t r;
    on_screen(&s, &k_screens[1]);
    for (int k = 0; k < 3; ++k) {
        static const int k_t[3] = { NS_T_LEFT, NS_T_PAGE, NS_T_RIGHT };
        CHECK(ns_box(&s, k_t[k], &r));
        const gfx_rect_t f = nui_foot_rect(k, NUI_FOOT_H);
        CHECK(r.x == f.x && r.y == f.y && r.w == f.w && r.h == f.h);
    }
    on_screen(&s, &k_screens[7]);       /* the scan */
    CHECK(ns_box(&s, NS_T_RIGHT, &r));
    CHECK(r.x == nui_foot_rect(2, NUI_FOOT_H).x);
    CHECK(!ns_box(&s, NS_T_PAGE, &r));
    on_screen(&s, &k_screens[4]);       /* the keyboard */
    CHECK(ns_box(&s, NS_T_KEY0 + NS_KB_PAGE, &r));
    CHECK(r.x == nui_foot_rect(1, NUI_FOOT_H).x);
    CHECK(ns_box(&s, NS_T_KEY0 + NS_KB_OK, &r));
    CHECK(r.x == nui_foot_rect(2, NUI_FOOT_H).x);
    on_screen(&s, &k_screens[6]);       /* the keypad */
    CHECK(ns_box(&s, NS_T_KEY0 + NS_KP_OK, &r));
    CHECK_EQ(r.y + r.h, NUI_FOOT_BOTTOM);
    CHECK_EQ(r.h, NUI_FOOT_H);
}

TEST_CASE(a_screen_draws_whole_once_then_only_the_splash_bar)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, 320, 240, 0);
    ns_t s;
    start(&s, RCNODE_LANG_DE);
    nsv_t v;
    nsv_init(&v);
    CHECK_EQ(nsv_render(&v, &c, &s, 1000u), 2);    /* the screen, the bar */
    CHECK_EQ(nsv_render(&v, &c, &s, 1000u), 0);
    CHECK_EQ(nsv_render(&v, &c, &s, 1100u), 1);    /* the bar shortened */
    (void)tap(&s, NS_T_SETUP, 2000u);
    CHECK_EQ(nsv_render(&v, &c, &s, 2000u), 1);
    CHECK_EQ(nsv_render(&v, &c, &s, 2100u), 0);
    (void)open_row(&s, 0);
    type(&s, "A", 2200u);
    CHECK_EQ(nsv_render(&v, &c, &s, 2200u), 1);
    /* Every screen draws, in both languages. */
    for (int lang = 0; lang < 2; ++lang) {
        for (size_t m = 0; m < sizeof k_screens / sizeof k_screens[0]; ++m) {
            nsv_init(&v);
            ns_t t;
            on_screen(&t, &k_screens[m]);
            t.lang = (uint8_t)lang;
            CHECK(nsv_render(&v, &c, &t, 2000u) >= 1);
        }
    }
    s.mode = NS_METER;
    CHECK_EQ(nsv_render(&v, &c, &s, 2300u), 0);
    CHECK_EQ(nsv_render(NULL, &c, &s, 0u), 0);
}

TEST_CASE(the_splash_button_is_node_ui_s_the_servo_node_shares)
{
    ns_t s;
    start(&s, RCNODE_LANG_EN);
    gfx_rect_t r;
    CHECK(ns_box(&s, NS_T_SETUP, &r));
    const gfx_rect_t sp = nui_splash_rect();
    CHECK(r.x == sp.x && r.y == sp.y && r.w == sp.w && r.h == sp.h);
    CHECK_EQ(sp.w, 200);
    CHECK_EQ(sp.h, 52);
    CHECK(sp.h >= NUI_MIN_H);
    CHECK_EQ(NUI_SPLASH_MS, NS_SPLASH_MS);
    CHECK_EQ(nui_splash_bar_w(NUI_SPLASH_MS), 320);
    CHECK_EQ(nui_splash_bar_w(5000u), 160);
    CHECK_EQ(nui_splash_bar_w(0u), 0);
    CHECK_EQ(nui_splash_bar_w(NUI_SPLASH_MS + 1u), 320);
}

/* SETUP shows no value it does not have: the rows say so, the choice offers
 * the parts found and nothing as in force, the keypad starts empty. */
TEST_CASE(a_shunt_or_address_that_cannot_be_read_waits_for_a_value)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    s.edit.shunt = NST_SHUNT_UNREAD;
    s.edit.i228 = NST_I228_UNREAD;
    char v[32];
    ns_row_value(&s, 2, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    ns_row_value(&s, 3, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    (void)open_row(&s, 2);
    const nscan_t r = scan_result();
    ns_scan_done(&s, &r);
    CHECK_EQ(ns_chips(&s), 2);           /* the two found, no chip 0xFF */
    (void)tap(&s, NS_T_AUTO, 3000u);
    CHECK_EQ(s.edit.i228, RCNODE_I228_AUTO);
    (void)open_row(&s, 3);
    CHECK_STR_EQ(s.num, "");
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK(s.refused);
    CHECK_EQ(s.edit.shunt, NST_SHUNT_UNREAD);
    digits(&s, "500", 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(s.edit.shunt, 500u);
}

int main(void)
{
    RUN(the_splash_ends_at_10s_and_not_before);
    RUN(setup_opens_from_the_splash_button_alone_for_the_whole_10s);
    RUN(setup_ends_after_60s_without_a_tap_and_a_link_changes_nothing);
    RUN(name_row_types_up_to_16_trims_and_back_keeps_the_old);
    RUN(the_keyboard_has_two_pages_that_reach_every_character);
    RUN(shunt_row_takes_50_to_10000_and_refuses_the_rest);
    RUN(scan_row_asks_a_scan_and_shows_every_answer);
    RUN(address_row_offers_auto_and_the_ina228s_found);
    RUN(every_found_address_stays_selectable_on_pages_of_12_chips);
    RUN(save_hands_the_edits_over_and_back_drops_them);
    RUN(three_pages_hold_the_seven_rows_and_page_cycles_them);
    RUN(screen_and_light_pick_from_page_1_range_from_page_2_and_back_returns);
    RUN(a_page_and_its_choice_end_after_60s_without_a_tap);
    RUN(range_picks_auto_fine_or_coarse_and_save_hands_it_over);
    RUN(every_text_fits_its_box_in_both_languages);
    RUN(no_two_targets_overlap_and_every_box_is_on_the_screen);
    RUN(every_control_is_48px_high_or_more);
    RUN(back_is_the_bottom_left_button_on_every_screen);
    RUN(a_keys_word_keeps_6px_to_its_ends);
    RUN(the_foot_row_is_node_ui_s_for_every_screen);
    RUN(a_screen_draws_whole_once_then_only_the_splash_bar);
    RUN(the_splash_button_is_node_ui_s_the_servo_node_shares);
    RUN(a_shunt_or_address_that_cannot_be_read_waits_for_a_value);
    return test_summary("node_setup");
}
