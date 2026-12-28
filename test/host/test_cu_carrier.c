/**
 * @file
 * @brief The generic IOmcu image on the rbmod carrier (fw_carrier.h) and the
 *         offer of the carrier's image on SETUP > UPDATES
 *         (coproc_update_screen.h).
 *
 * Under test: the rule at each boundary -- no signal, the INA3221 alone,
 * the PD mini alone, both; each fact of a signal one step off (pins, the
 * address, FLAGS, the die ID, a read not yet taken); a board-1 IOmcu on
 * the logic analyser image; board 2, the IOmcu after the switch, and the
 * other boards never; board 2 then offered its own image as before.  And
 * the screens: the rbmod check READY whatever the versions, held by
 * ARMED, the radio and an install as any offer; the band line naming
 * rcbench-iomcu-rbmod whatever the opening waits for, the card's reason,
 * the 2s hold's START; a generic offer without the carrier unchanged; a
 * START held for the generic offer spent unused once the rbmod offer
 * replaced it, a hold drained after the offer changed starting nothing
 * on UPDATES and on SINGLE UPDATES, and the rbmod image started only by
 * a hold of its own.  And
 * the update's step and failure lines, moved from the panel.
 *
 * SPDX-License-Identifier: MIT
 */
#include "upd_rig.h"

#include "coproc_update_screen.h"
#include "fw_carrier.h"
#include "fw_install.h"
#include "ina3221.h"
#include "link_pages_sense.h"
#include "link_update_host.h"
#include "out_bind.h"
#include "supply_refusal.h"
#include "upd_single.h"
#include "upd_wiz_view.h"
#include "upd_wizard.h"
#include "../../shared/ui/update/coproc_update_screen_test.h"

/* ------------------------------------------------------------ the rule */

/** @brief The carrier with the generic image: both signals standing. */
static fw_carrier_facts_t carrier(void)
{
    return (fw_carrier_facts_t){
        .board = (uint16_t)OUTBIND_BOARD_PICO_HEADER,
        .sense_known = true, .sda = 16, .scl = 17, .i3221_addr = 0x40u,
        .sense_flags = (uint16_t)(LINK_SN_BUS_OPEN | LINK_SN_I3221_ONLINE
                                  | LINK_SN_I3221_ID_OK),
        .i3221_id = 0x3220u,
        .supply_known = true, .pd_tx = 7, .pd_rx = 6, .pd_online = true,
    };
}

/** @brief The facts of a generic board with neither part read. */
static fw_carrier_facts_t bare(void)
{
    return (fw_carrier_facts_t){
        .board = (uint16_t)OUTBIND_BOARD_PICO_HEADER,
        .sda = -1, .scl = -1, .pd_tx = -1, .pd_rx = -1,
    };
}

/* The rule's constants are the board table's and the part's own. */
TEST_CASE(the_rules_numbers_are_the_boards_and_the_parts)
{
    CHECK_EQ(FW_CARRIER_GENERIC_BOARD, (unsigned)OUTBIND_BOARD_PICO_HEADER);
    CHECK_EQ(FW_CARRIER_I3221_ID, INA3221_DIE);
    CHECK_EQ(FW_CARRIER_SIG_ALL, 0x03u);
}

/* No signal, one, the other, both: only both is the carrier. */
TEST_CASE(both_signals_and_only_both_are_the_carrier)
{
    fw_carrier_facts_t f = bare();
    CHECK_EQ(fw_carrier_signals(&f), 0u);
    CHECK(!fw_carrier_generic_on_rbmod(&f));

    /* A bench built by hand with its INA3221 module at 0x40 on the
     * default bus: one signal, no offer. */
    f = carrier();
    f.supply_known = false;
    f.pd_tx = -1;
    f.pd_rx = -1;
    f.pd_online = false;
    CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_I3221);
    CHECK(!fw_carrier_generic_on_rbmod(&f));

    /* A PD mini on GPIO 7/6 and no INA3221: one signal, no offer. */
    f = carrier();
    f.sense_flags = 0u;
    f.i3221_id = 0u;
    f.i3221_addr = 0u;
    CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_PDMINI);
    CHECK(!fw_carrier_generic_on_rbmod(&f));

    f = carrier();
    CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_ALL);
    CHECK(fw_carrier_generic_on_rbmod(&f));

    CHECK_EQ(fw_carrier_signals(NULL), 0u);
    CHECK(!fw_carrier_generic_on_rbmod(NULL));
}

/* Each fact of the INA3221's signal one step off drops it, and the
 * offer with it. */
TEST_CASE(the_ina3221_signal_needs_every_fact)
{
    for (int i = 0; i < 9; ++i) {
        fw_carrier_facts_t f = carrier();
        switch (i) {
        case 0: f.sense_known = false; break;
        case 1: f.sda = 18; break;                 /* the other bus      */
        case 2: f.scl = 19; break;
        case 3: f.i3221_addr = 0x41u; break;       /* the next address   */
        case 4: f.sense_flags &= (uint16_t)~LINK_SN_I3221_ONLINE; break;
        case 5: f.sense_flags &= (uint16_t)~LINK_SN_I3221_ID_OK; break;
        case 6: f.sense_flags |= (uint16_t)LINK_SN_I3221_ID_WRONG; break;
        case 7: f.i3221_id = 0x3221u; break;       /* one past the die ID */
        default: f.sda = -1; f.scl = -1; break;    /* the bus not set    */
        }
        CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_PDMINI);
        CHECK(!fw_carrier_generic_on_rbmod(&f));
    }
}

/* Each fact of the PD mini's signal off drops it: its pins swapped, one
 * step off, the module silent, no read yet. */
TEST_CASE(the_pdmini_signal_needs_its_pins_and_an_answer)
{
    for (int i = 0; i < 6; ++i) {
        fw_carrier_facts_t f = carrier();
        switch (i) {
        case 0: f.supply_known = false; break;
        case 1: f.pd_tx = 6; f.pd_rx = 7; break;   /* swapped            */
        case 2: f.pd_tx = 8; break;
        case 3: f.pd_rx = 5; break;
        case 4: f.pd_online = false; break;
        default: f.pd_tx = -1; f.pd_rx = -1; break;
        }
        CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_I3221);
        CHECK(!fw_carrier_generic_on_rbmod(&f));
    }
}

/* Both signals on any board but 1, or on the logic analyser image: no
 * offer.  Board 2 is the IOmcu after the switch: it is offered its own
 * image, the normal path. */
TEST_CASE(only_the_generic_board_on_its_normal_image_is_offered)
{
    fw_carrier_facts_t f = carrier();
    f.la_image = true;
    CHECK_EQ(fw_carrier_signals(&f), FW_CARRIER_SIG_ALL);
    CHECK(!fw_carrier_generic_on_rbmod(&f));

    static const uint16_t k_other[] = {
        (uint16_t)OUTBIND_BOARD_UNKNOWN, (uint16_t)OUTBIND_BOARD_RBMOD,
        (uint16_t)OUTBIND_BOARD_RSN, (uint16_t)OUTBIND_BOARD_RSN9, 0xFFFFu,
    };
    for (size_t i = 0; i < sizeof(k_other) / sizeof(k_other[0]); ++i) {
        f = carrier();
        f.board = k_other[i];
        CHECK(!fw_carrier_generic_on_rbmod(&f));
    }

    /* After the switch the IOmcu reports board 2 and its image is the
     * carrier's, the same entry the offer sent. */
    static const uint8_t k_generic[4] = { 1u, 2u, 3u, 4u };
    static const uint8_t k_rbmod[4] = { 5u, 6u, 7u, 8u };
    const fw_coproc_image_t tab[2] = {
        { (uint16_t)OUTBIND_BOARD_PICO_HEADER, k_generic, 4u },
        { (uint16_t)OUTBIND_BOARD_RBMOD, k_rbmod, 4u },
    };
    const fw_coproc_image_t *img =
        fw_coproc_image(tab, 2u, (uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK(img == &tab[1]);
    CHECK(img != NULL && img->image == k_rbmod);
}

/* ------------------------------------------------------------ the offer */

static cu_driver_t g_drv;
static cu_feed_t   g_feed;

/** @brief The menu, nothing offered, the driver fresh; an IOmcu on the
 *         build this panel carries. */
static void drive_fresh(void)
{
    fresh();
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_set_alert(NULL);
    memset(&g_drv, 0, sizeof(g_drv));
    memset(&g_feed, 0, sizeof(g_feed));
    g_feed.running = (cu_version_t){ 0, 19, 0, 0u };
    g_feed.carried = (cu_version_t){ 0, 19, 0, 0u };
    g_feed.have_image = true;
    g_feed.reachable = true;
    g_feed.check = CU_CHECK_SAME;
}

/** @brief One frame of the driver. */
static cu_hand_t frame(bool unsafe)
{
    cu_hand_t h;
    coproc_update_drive(&g_drv, &g_feed, unsafe, &h);
    return h;
}

/** @brief The rbmod image's offer, as fw_cu_pass() publishes it. */
static void offer_rbmod(void)
{
    g_feed.check = CU_CHECK_RBMOD;
    g_feed.offered = true;
    ++g_feed.offer_gen;
}

static bool band_says(ui_text_id_t id)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, ui_tr(id)) == 0;
}

static bool card_has(const char *part)
{
    upd_wiz_t w;
    upd_wiz_now(&w);
    const int n = upd_wiz_card_build(&w);
    for (int i = 0; i < n; ++i) {
        if (strstr(upd_wiz_card_para(i), part) != NULL) {
            return true;
        }
    }
    return false;
}

/* The rbmod check on the carried build is READY, where the same build
 * without the carrier is SAME; ARMED, the radio and an install hold it as
 * any offer. */
TEST_CASE(the_rbmod_check_is_ready_whatever_the_versions)
{
    drive_fresh();
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, false), CU_SEC_SAME);
    g_feed.check = CU_CHECK_RBMOD;
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, false), CU_SEC_READY);
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, true), CU_SEC_UNSAFE);
    g_feed.radio_up = true;
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, false), CU_SEC_RADIO);
    g_feed.radio_up = false;
    g_feed.installing = true;
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, false), CU_SEC_INSTALL);
    g_feed.installing = false;
    g_feed.reachable = false;
    CHECK_EQ(coproc_update_section(&g_drv, &g_feed, false), CU_SEC_NO_LINK);
}

/* The offer opens UPDATES at step 2 on a SAFE bench and the band names the
 * image; the card gives the reason; the 2s hold hands over a START. */
TEST_CASE(the_rbmod_offer_names_the_image_and_its_hold_starts_it)
{
    drive_fresh();
    offer_rbmod();
    (void)frame(false);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    CHECK(band_says(TX_ALERT_CU_RBMOD));
    CHECK(strstr(ui_tr(TX_ALERT_CU_RBMOD), "rcbench-iomcu-rbmod") != NULL);
    CHECK(upd_screen_coproc()->rbmod);
    CHECK_EQ(upd_screen_coproc()->sec, CU_SEC_READY);
    upd_wiz_t w;
    upd_wiz_now(&w);
    CHECK_EQ(w.current, (unsigned)UPD_WIZ_IOMCU);
    CHECK_EQ(w.step[UPD_WIZ_IOMCU].state, UPD_WIZ_OPEN);
    CHECK(card_has(ui_tr(TX_UPD_CU_RBMOD)));

    const char *line = NULL;
    gfx_color_t col = UI_TEXT;
    upd_cu_text(upd_screen_coproc(), &line, &col);
    CHECK_STR_EQ(line, ui_tr(TX_UPD_CU_RBMOD));
    CHECK_EQ(col, UI_WARN);

    /* 1.99s starts nothing; 2.00s does. */
    ev(upd(), TOUCH_EVENT_DOWN, 1, UP_ACT_X, UP_ACT_Y, 0);
    float left = UI_HOLD_S - 0.01f;
    while (left > 0.0f) {
        const float dt = left > UI_HOLD_MAX_CREDIT_S ? UI_HOLD_MAX_CREDIT_S
                                                     : left;
        upd()->tick(dt);
        left -= dt;
    }
    CHECK_EQ(frame(false).starts, 0u);
    upd()->tick(0.02f);
    CHECK_EQ(frame(false).starts, 1u);
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);

    /* In German the band names the image as well. */
    ui_text_set_language(UI_LANG_DE);
    CHECK(strstr(ui_tr(TX_ALERT_CU_RBMOD), "rcbench-iomcu-rbmod") != NULL);
    CHECK(strstr(ui_tr(TX_UPD_CU_RBMOD), "rcbench-iomcu-rbmod") != NULL);
    ui_text_set_language(UI_LANG_EN);
}

/* ARMED: UPDATES stays shut, the band still names the image, the step
 * held with its reason on the card; SAFE opens it. */
TEST_CASE(an_armed_bench_holds_the_rbmod_offer_back)
{
    drive_fresh();
    offer_rbmod();
    (void)frame(true);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    CHECK(band_says(TX_ALERT_CU_RBMOD));
    CHECK_EQ(upd_screen_coproc()->sec, CU_SEC_UNSAFE);
    upd_wiz_t w;
    upd_wiz_now(&w);
    CHECK_EQ(w.step[UPD_WIZ_IOMCU].state, UPD_WIZ_HELD);
    CHECK(card_has(ui_tr(TX_UPD_CU_RBMOD)));
    (void)frame(false);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
}

/* Whatever the panel has of Wi-Fi, a home network, a release or a card, the
 * carrier's image is in the panel: YES to the question (board_ask.h) opens
 * UPDATES a moment before the offer, and step 2 then takes the hold.  A
 * newer release or its check stands before it as step 1: its card names
 * step 2 and SKIP THIS STEP, which leads there. */
TEST_CASE(updates_opened_by_yes_leads_to_the_carriers_image_in_every_state)
{
    upd_wiz_t w;
    for (int i = 0; i < 5; ++i) {
        drive_fresh();
        switch (i) {
        case 0: g_v.unavailable = true; break;      /* no Wi-Fi          */
        case 1: g_v.have_net = false; break;        /* no home network   */
        case 2: break;                              /* no release checked */
        case 3:                                     /* the check failed  */
            g_v.job = UPD_JOB_CHECK;
            g_v.phase = UPD_PH_ENDED;
            g_v.got = UPD_GOT_BLOCKED;
            break;
        default:                                    /* a failed download */
            g_v.job = UPD_JOB_DOWNLOAD;
            g_v.phase = UPD_PH_ENDED;
            g_v.got = UPD_GOT_INSTALL;
            break;
        }
        push();
        ui_router_goto(SCREEN_UPDATES);
        (void)frame(false);
        offer_rbmod();
        (void)frame(false);
        upd_wiz_now(&w);
        CHECK_EQ(w.current, (unsigned)UPD_WIZ_IOMCU);
        CHECK_EQ(w.act, UPD_WIZ_ACT_IOMCU);
        CHECK(w.act_live);
        CHECK(card_has(ui_tr(TX_UPD_CU_RBMOD)));
    }

    /* The radio on, or the bench not SAFE: grey, with its reason. */
    drive_fresh();
    ui_router_goto(SCREEN_UPDATES);
    offer_rbmod();
    g_feed.radio_up = true;
    (void)frame(false);
    CHECK(card_has(ui_tr(TX_UPD_CU_RADIO)));
    g_feed.radio_up = false;
    (void)frame(true);
    CHECK(card_has(supply_refusal_gate(SUPPLY_GATE_IOMCU)));

    for (int net = 0; net < 2; ++net) {
        drive_fresh();
        set_newer();
        g_v.have_net = net != 0;
        push();
        ui_router_goto(SCREEN_UPDATES);
        (void)frame(false);
        CHECK(!card_has(ui_tr(TX_UPD_WIZ_THEN_RBMOD)));
        offer_rbmod();
        for (int l = 0; l < UI_LANG_COUNT; ++l) {
            ui_text_set_language((ui_lang_t)l);
            (void)frame(false);
            upd_wiz_now(&w);
            CHECK_EQ(w.current, (unsigned)UPD_WIZ_PANEL);
            CHECK(card_has(ui_tr(TX_UPD_WIZ_THEN_RBMOD)));
            CHECK(strstr(ui_tr(TX_UPD_WIZ_THEN_RBMOD),
                         ui_tr(TX_UPD_WIZ_SKIP)) != NULL);
        }
        ui_text_set_language(UI_LANG_EN);
        CHECK(w.can_skip);
        tap(upd(), UP_ACT_X, UP_SKIP_Y);
        (void)frame(false);
        upd_wiz_now(&w);
        CHECK_EQ(w.current, (unsigned)UPD_WIZ_IOMCU);
        CHECK(w.act_live);
    }
}

/* Without the carrier the offer is the generic one, as before: its own
 * band line, no reason, nothing on the card about the carrier. */
TEST_CASE(a_generic_board_without_the_carrier_gets_no_warning)
{
    drive_fresh();
    (void)frame(false);
    CHECK(ui_router_alert() == NULL);
    CHECK(!upd_screen_coproc()->rbmod);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);

    g_feed.check = CU_CHECK_DIFFERENT;
    g_feed.running = (cu_version_t){ 0, 18, 0, 0u };
    g_feed.offered = true;
    ++g_feed.offer_gen;
    (void)frame(false);
    CHECK(band_says(TX_ALERT_CU_OFFER));
    CHECK(!upd_screen_coproc()->rbmod);
    CHECK(!card_has(ui_tr(TX_UPD_CU_RBMOD)));
}

/** @brief Hold UPDATES' current step control for @p s seconds. */
static void step_hold(float s)
{
    ev(upd(), TOUCH_EVENT_DOWN, 1, UP_ACT_X, UP_ACT_Y, 0);
    while (s > 0.0f) {
        const float dt = s > UI_HOLD_MAX_CREDIT_S ? UI_HOLD_MAX_CREDIT_S : s;
        upd()->tick(dt);
        s -= dt;
    }
}

/* The hold completes on the generic offer and the carrier's signals
 * replace the offer before the control task takes the START: the START
 * does not fit, nothing installs, the rbmod offer shows.  A hold of its
 * own on the rbmod offer gives a START that fits. */
TEST_CASE(a_start_held_for_the_generic_offer_never_installs_the_rbmod_image)
{
    drive_fresh();
    g_feed.check = CU_CHECK_DIFFERENT;
    g_feed.running = (cu_version_t){ 0, 18, 0, 0u };
    g_feed.offered = true;
    g_feed.offer_gen = 1u;
    (void)frame(false);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    CHECK(!upd_screen_coproc()->rbmod);

    step_hold(UI_HOLD_S + 0.02f);
    const cu_hand_t h = frame(false);
    CHECK_EQ(h.starts, 1u);
    CHECK_EQ(h.start_gen, 1u);
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);

    /* The control task: the rbmod offer published (gen 2) before it takes
     * the START, which then does not fit and is spent; the offer standing
     * is made again (gen 3). */
    offer_rbmod();
    CHECK_EQ(g_feed.offer_gen, 2u);
    CHECK(!fw_cu_start_fits(h.start_gen, g_feed.offer_gen));
    g_feed.starts_taken = 1u;
    ++g_feed.offer_gen;
    (void)frame(false);
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    CHECK(upd_screen_coproc()->rbmod);
    CHECK_EQ(upd_screen_coproc()->sec, CU_SEC_READY);
    upd_wiz_t w;
    upd_wiz_now(&w);
    CHECK_EQ(w.current, (unsigned)UPD_WIZ_IOMCU);
    CHECK(card_has(ui_tr(TX_UPD_CU_RBMOD)));
    /* No hold under way: nothing more starts by itself. */
    CHECK_EQ(frame(false).starts, 0u);

    /* A fresh 2s hold on the rbmod offer: a START that fits. */
    ev(upd(), TOUCH_EVENT_UP, 1, UP_ACT_X, UP_ACT_Y, 0);
    step_hold(UI_HOLD_S + 0.02f);
    const cu_hand_t h2 = frame(false);
    CHECK_EQ(h2.starts, 1u);
    CHECK_EQ(h2.start_gen, 3u);
    CHECK(fw_cu_start_fits(h2.start_gen, g_feed.offer_gen));

    /* The same generation fits; every other does, at the wrap too, not. */
    CHECK(fw_cu_start_fits(0xFFFFFFFFu, 0xFFFFFFFFu));
    CHECK(!fw_cu_start_fits(0xFFFFFFFFu, 0u));
    CHECK(!fw_cu_start_fits(0u, 1u));
}

/* The exact interleaving: UPDATES shows the generic offer (gen 1), the
 * hold completes in the router's tick, and the rbmod offer (gen 2) is in
 * the feed before the next drive: the drained hold is for the offer on
 * screen, not the new one, and starts nothing; the rbmod offer shows; a
 * fresh 2s hold on it hands over a START for gen 2.  The same through
 * SINGLE UPDATES' section, whose hold drains through the same latch. */
TEST_CASE(a_hold_drained_after_the_offer_changed_starts_nothing)
{
    for (int single = 0; single < 2; ++single) {
        drive_fresh();
        g_feed.check = CU_CHECK_DIFFERENT;
        g_feed.running = (cu_version_t){ 0, 18, 0, 0u };
        g_feed.offered = true;
        g_feed.offer_gen = 1u;
        (void)frame(false);
        CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
        CHECK_EQ(upd_screen_coproc()->offer_gen, 1u);
        int x = UP_ACT_X;
        int y = UP_ACT_Y;
        if (single != 0) {
            upd_open_single(upd());
            (void)frame(false);
            x = UP_BTN_X;
            y = UP_CU_Y;
        }

        ev(upd(), TOUCH_EVENT_DOWN, 1, x, y, 0);
        float left = UI_HOLD_S + 0.02f;
        while (left > 0.0f) {
            const float dt = left > UI_HOLD_MAX_CREDIT_S
                                 ? UI_HOLD_MAX_CREDIT_S : left;
            upd()->tick(dt);
            left -= dt;
        }
        /* The control task publishes the rbmod offer before the frame. */
        offer_rbmod();
        CHECK_EQ(g_feed.offer_gen, 2u);
        const cu_hand_t h = frame(false);
        CHECK_EQ(h.starts, 0u);
        CHECK_EQ(g_drv.starts_sent, 0u);
        CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
        CHECK(upd_screen_coproc()->rbmod);
        CHECK_EQ(upd_screen_coproc()->offer_gen, 2u);
        CHECK_EQ(frame(false).starts, 0u);

        /* A fresh 2s hold on the rbmod offer. */
        ev(upd(), TOUCH_EVENT_UP, 1, x, y, 0);
        (void)frame(false);
        ev(upd(), TOUCH_EVENT_DOWN, 1, x, y, 0);
        left = UI_HOLD_S + 0.02f;
        while (left > 0.0f) {
            const float dt = left > UI_HOLD_MAX_CREDIT_S
                                 ? UI_HOLD_MAX_CREDIT_S : left;
            upd()->tick(dt);
            left -= dt;
        }
        const cu_hand_t h2 = frame(false);
        CHECK_EQ(h2.starts, 1u);
        CHECK_EQ(h2.start_gen, 2u);
        CHECK(fw_cu_start_fits(h2.start_gen, g_feed.offer_gen));
    }
}

/** @brief Tick UPDATES @p s seconds in steps the hold credits whole. */
static void upd_ticks(float s)
{
    while (s > 0.0f) {
        const float dt = s > UI_HOLD_MAX_CREDIT_S ? UI_HOLD_MAX_CREDIT_S : s;
        upd()->tick(dt);
        s -= dt;
    }
}

/* A hold under way when the offer changes: pressed on gen 1, the rbmod
 * offer (gen 2) handed in at 1000ms, the finger kept down to 2100ms: no
 * START, the hold ended unfired (the wizard's no longer holds; on SINGLE
 * UPDATES a second finger is taken, which one press at a time refuses
 * while the first still holds).  A new press on gen 2 for 2s hands over a
 * START for gen 2.  On UPDATES' step and on SINGLE UPDATES. */
TEST_CASE(an_offer_change_ends_every_iomcu_hold_under_way)
{
    for (int single = 0; single < 2; ++single) {
        drive_fresh();
        g_feed.check = CU_CHECK_DIFFERENT;
        g_feed.running = (cu_version_t){ 0, 18, 0, 0u };
        g_feed.offered = true;
        g_feed.offer_gen = 1u;
        (void)frame(false);
        CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
        int x = UP_ACT_X;
        int y = UP_ACT_Y;
        if (single != 0) {
            upd_open_single(upd());
            (void)frame(false);
            x = UP_BTN_X;
            y = UP_CU_Y;
        }
        ev(upd(), TOUCH_EVENT_DOWN, 1, x, y, 0);
        CHECK(single != 0 || upd_wiz_holding());
        upd_ticks(1.0f);
        CHECK_EQ(frame(false).starts, 0u);

        offer_rbmod();                         /* gen 2 at 1000ms */
        CHECK_EQ(frame(false).starts, 0u);
        CHECK(!upd_wiz_holding());
        upd_ticks(1.1f);                       /* the finger stays: 2100ms */
        CHECK_EQ(frame(false).starts, 0u);
        CHECK_EQ(frame(false).starts, 0u);
        CHECK_EQ(g_drv.starts_sent, 0u);
        CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
        CHECK(upd_screen_coproc()->rbmod);

        /* A new press on gen 2: finger 2, the first one still down. */
        ev(upd(), TOUCH_EVENT_DOWN, 2, x, y, 0);
        CHECK(single != 0 || upd_wiz_holding());
        upd_ticks(UI_HOLD_S - 0.01f);
        CHECK_EQ(frame(false).starts, 0u);
        upd_ticks(0.02f);
        const cu_hand_t h = frame(false);
        CHECK_EQ(h.starts, 1u);
        CHECK_EQ(h.start_gen, 2u);
        CHECK(fw_cu_start_fits(h.start_gen, g_feed.offer_gen));
        ev(upd(), TOUCH_EVENT_UP, 2, x, y, 0);
        ev(upd(), TOUCH_EVENT_UP, 1, x, y, 0);
    }

    /* A completed hold not yet taken is dropped by another offer, and a
     * latch set for an offer no longer shown sets nothing. */
    drive_fresh();
    g_feed.check = CU_CHECK_DIFFERENT;
    g_feed.offered = true;
    g_feed.offer_gen = 1u;
    (void)frame(false);
    upd_single_fire_coproc(1u);
    upd_single_offer_changed();
    CHECK(!upd_screen_take_coproc());
    upd_single_fire_coproc(7u);
    CHECK(!upd_screen_take_coproc());
}

/* ------------------------------------------ the update's step and why */

TEST_CASE(each_phase_has_its_step_and_each_result_its_reason)
{
    CHECK_EQ(coproc_update_step_of(LINK_UPH_PREPARE), CU_STEP_PREPARE);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_BEGIN), CU_STEP_SEND);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_SEND), CU_STEP_SEND);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_RESYNC), CU_STEP_SEND);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_FINISH), CU_STEP_SEND);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_VERIFY), CU_STEP_VERIFY);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_ACTIVATE), CU_STEP_VERIFY);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_RESTARTING), CU_STEP_RESTART);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_BUY), CU_STEP_BUY);
    CHECK_EQ(coproc_update_step_of(LINK_UPH_DONE), CU_STEP_BUY);
    CHECK_EQ(coproc_update_step_of(0xFFu), CU_STEP_PREPARE);

    ui_text_set_language(UI_LANG_EN);
    static const struct {
        uint8_t      result;
        ui_text_id_t id;
    } k_why[] = {
        { LINK_UPH_NO_ANSWER,     TX_CU_WHY_NO_ANSWER },
        { LINK_UPH_BAD_DIGEST,    TX_CU_WHY_DIGEST },
        { LINK_UPH_BUSY,          TX_CU_WHY_BUSY },
        { LINK_UPH_RESTARTED_OUT, TX_CU_WHY_RESTARTS },
        { LINK_UPH_NOT_STARTED,   TX_CU_WHY_NOT_STARTED },
    };
    char why[48];
    for (size_t i = 0; i < sizeof(k_why) / sizeof(k_why[0]); ++i) {
        coproc_update_why(k_why[i].result, 0u, why, sizeof(why));
        CHECK_STR_EQ(why, ui_tr(k_why[i].id));
    }
    char want[48];
    (void)snprintf(want, sizeof(want), ui_tr(TX_CU_WHY_REFUSED), 65535u);
    coproc_update_why(LINK_UPH_REFUSED, 65535u, why, sizeof(why));
    CHECK_STR_EQ(why, want);
    (void)snprintf(want, sizeof(want), ui_tr(TX_CU_WHY_REFUSED), 7u);
    coproc_update_why(0xFFu, 7u, why, sizeof(why));
    CHECK_STR_EQ(why, want);
    /* No buffer, or none to write into: nothing written. */
    why[0] = 'x';
    coproc_update_why(LINK_UPH_BUSY, 0u, why, 0u);
    CHECK_EQ(why[0], 'x');
    coproc_update_why(LINK_UPH_BUSY, 0u, NULL, sizeof(why));
}

int main(void)
{
    RUN(the_rules_numbers_are_the_boards_and_the_parts);
    RUN(both_signals_and_only_both_are_the_carrier);
    RUN(the_ina3221_signal_needs_every_fact);
    RUN(the_pdmini_signal_needs_its_pins_and_an_answer);
    RUN(only_the_generic_board_on_its_normal_image_is_offered);
    RUN(the_rbmod_check_is_ready_whatever_the_versions);
    RUN(the_rbmod_offer_names_the_image_and_its_hold_starts_it);
    RUN(an_armed_bench_holds_the_rbmod_offer_back);
    RUN(updates_opened_by_yes_leads_to_the_carriers_image_in_every_state);
    RUN(a_generic_board_without_the_carrier_gets_no_warning);
    RUN(a_start_held_for_the_generic_offer_never_installs_the_rbmod_image);
    RUN(a_hold_drained_after_the_offer_changed_starts_nothing);
    RUN(an_offer_change_ends_every_iomcu_hold_under_way);
    RUN(each_phase_has_its_step_and_each_result_its_reason);
    return test_summary("cu_carrier");
}
