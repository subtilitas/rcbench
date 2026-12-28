/**
 * @file
 * @brief SERVO NODE's OFFs (`srvn_gate.c`, `srvn_screen.h`) through the
 *        router: each goes out on the press also while the node is linked
 *        and sends no frame, and names its reason without a link; leaving
 *        then sends SAFE unless the node was seen SAFE; an OFF always fits
 *        the queue and undoes the ONs in it; an OFF, a trip, a STOP and an
 *        OFF pressed on the node end the running holds.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_power.h"
#include "srvn_rig.h"

#include "link_pages_power.h"

TEST_CASE(the_queue_keeps_an_off_when_full)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_PASS);
    for (int i = 0; i < 20; ++i) {
        tap_part(SRVN_P_RESET_COUNTS, 0);
    }
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    int x = 0, y = 0;
    center(SRVN_P_ALL_OFF, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    touch(x, y, TOUCH_EVENT_UP, 1);
    bool off = false;
    srvn_req_t r;
    while (srvn_screen_take(&r)) {
        off = off || (r.kind == SRVN_REQ_PORT && r.on == 0u);
    }
    CHECK(off);
}

TEST_CASE(offs_are_never_dropped_and_undo_the_ons_queued)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* 30 OFF presses of S1 while the view still shows it on, then RAIL
     * OFF and DISARM's SAFE: all three kinds come out, once each. */
    int x = 0, y = 0;
    center(SRVN_P_PORT, 0, &x, &y);
    for (int i = 0; i < 30; ++i) {
        touch(x, y, TOUCH_EVENT_DOWN, 1);
        touch(x, y, TOUCH_EVENT_UP, 1);
    }
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 2);
    touch(x, y, TOUCH_EVENT_UP, 2);
    ui_router_goto(SCREEN_SERVO);   /* leaving: no SAFE, nothing armed */
    srvn_req_t r;
    unsigned port = 0u, rail = 0u, n = 0u;
    while (srvn_screen_take(&r)) {
        ++n;
        port += r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == 0x0001u ? 1u : 0u;
        rail += r.kind == SRVN_REQ_RAIL && r.on == 0u ? 1u : 0u;
    }
    CHECK_EQ(port, 1u);
    CHECK_EQ(rail, 1u);
    CHECK_EQ(n, 2u);
    /* A RAIL ON queued before a RAIL OFF does not go after it. */
    node(&v, false);
    open(&v);
    hold(SRVN_P_RAIL, 0, UI_HOLD_S + 0.1f, 1, true);
    node(&v, true);
    srvn_screen_set_view(&v, 1100u);
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(all_ports_off_ends_every_port_on_queued_and_owed)
{
    srv_view_t v;
    node(&v, true);   /* S1 on */
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    hold(SRVN_P_PORT, 1, UI_HOLD_S + 0.1f, 1, true);   /* S2's ON queued */
    int x = 0, y = 0;
    center(SRVN_P_ALL_OFF, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(r.a, RCNODE_SPT_PORTS);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* S2's ON is gone */
    /* An ON already handed to the controller: the OFF of all nine ends it
     * there too, and RAIL OFF ends a rail ON owed. */
    srv_node_t c;
    srv_node_init(&c);
    c.en = true;
    c.linked = true;
    c.info_ok = true;
    c.bonded = true;
    const srvn_req_t on = { SRVN_REQ_PORT, 1u, 0x0002u, 0u };
    CHECK(srvn_req_apply(&c, &on, 0u));
    CHECK_EQ(c.port_on_due, 0x0002u);
    CHECK(srvn_req_apply(&c, &r, 0u));
    CHECK_EQ(c.port_on_due, 0u);
    CHECK_EQ(c.port_off_due, RCNODE_SPT_PORTS);
    const srvn_req_t ron = { SRVN_REQ_RAIL, 1u, 0u, 0u };
    const srvn_req_t roff = { SRVN_REQ_RAIL, 0u, 0u, 0u };
    CHECK(srvn_req_apply(&c, &ron, 0u));
    CHECK(srvn_req_apply(&c, &on, 0u));
    CHECK(srvn_req_apply(&c, &roff, 0u));
    CHECK(!c.rail_on_due);
    CHECK_EQ(c.port_on_due, 0u);
    CHECK(c.rail_off_due);
}

/** @brief Frames of 1/60s for @p s seconds. */
static void frames(float s)
{
    for (int i = 0; i < (int)(s * 60.0f + 0.5f); ++i) {
        ui_router_tick(DT);
    }
}

TEST_CASE(an_off_by_another_finger_ends_every_running_on_hold)
{
    srv_view_t v;
    node(&v, true);   /* S1 on, the rail on */
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* Finger 1 holds S2's ON; finger 2 presses ALL PORTS OFF; finger 1
     * stays down past 2s, then lifts. */
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    center(SRVN_P_PORT, 1, &x1, &y1);
    touch(x1, y1, TOUCH_EVENT_DOWN, 1);
    frames(0.5f);
    center(SRVN_P_ALL_OFF, 0, &x2, &y2);
    touch(x2, y2, TOUCH_EVENT_DOWN, 2);
    touch(x2, y2, TOUCH_EVENT_UP, 2);
    frames(UI_HOLD_S + 0.5f);
    touch(x1, y1, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* no ON after the OFF */
    /* The same for a raise's hold and RAIL OFF. */
    tap_part(SRVN_P_MV_UP, 0);
    center(SRVN_P_MV_SET, 0, &x1, &y1);
    touch(x1, y1, TOUCH_EVENT_DOWN, 1);
    frames(1.0f);
    center(SRVN_P_RAIL, 0, &x2, &y2);
    touch(x2, y2, TOUCH_EVENT_DOWN, 2);
    touch(x2, y2, TOUCH_EVENT_UP, 2);
    frames(UI_HOLD_S);
    touch(x1, y1, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    r = next();
    CHECK_EQ(r.kind, SRVN_REQ_RAIL);
    CHECK_EQ(r.on, 0u);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

TEST_CASE(a_rail_trip_ends_the_running_hold_and_drops_the_queued_ons)
{
    srv_view_t v;
    node(&v, true);
    open(&v);
    tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
    /* S3's ON taken and queued; a raise waiting for its hold. */
    hold(SRVN_P_PORT, 2, UI_HOLD_S + 0.1f, 1, true);
    tap_part(SRVN_P_MV_UP, 0);
    /* S2's ON held; the rail trips at 1.5s; the contact stays past 2s. */
    int x = 0, y = 0;
    center(SRVN_P_PORT, 1, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    frames(1.5f);
    v.trips = 1u;
    v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_RAIL);
    srvn_screen_set_view(&v, 1100u);
    frames(1.0f);
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);   /* no ON, queued or new */
    ui_router_set_alert(NULL);
    hold(SRVN_P_MV_SET, 0, UI_HOLD_S + 0.1f, 1, true);   /* no raise waits */
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    /* A new hold after the trip is taken again. */
    hold(SRVN_P_PORT, 1, UI_HOLD_S + 0.1f, 1, true);
    const srvn_req_t r = next();
    CHECK_EQ(r.kind, SRVN_REQ_PORT);
    CHECK_EQ(r.on, 1u);
    CHECK_EQ(r.a, 0x0002u);
    CHECK(r.b != 0u);                       /* its hold's number */
    hold(SRVN_P_ACTIVE_ON, 0, UI_HOLD_S + 0.1f, 1, true);
    const srvn_req_t all = next();
    CHECK_EQ(all.kind, SRVN_REQ_PORT);
    CHECK_EQ(all.on, 1u);
    CHECK_EQ(all.b, r.b + 1u);
}

TEST_CASE(a_stop_latched_during_a_hold_ends_it)
{
    srv_view_t v;
    node(&v, false);
    open(&v);
    int x = 0, y = 0;
    center(SRVN_P_RAIL, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    frames(1.0f);
    ui_bench_status_t st = *ui_router_status();
    st.stop_latched = true;
    ui_router_set_status(&st);
    frames(UI_HOLD_S);
    touch(x, y, TOUCH_EVENT_UP, 1);
    ui_router_tick(DT);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    st.stop_latched = false;
    ui_router_set_status(&st);
}

/* An OFF pressed on the node under a hold here, and up to 500ms before one:
 * the hold ends and sends nothing, and the band says why.  One
 * begun 500ms after it is taken. */
TEST_CASE(an_off_pressed_on_the_node_ends_the_holds_of_the_panel)
{
    static const srvn_part_t k_part[] = { SRVN_P_RAIL, SRVN_P_ARM };
    for (unsigned i = 0u; i < 4u; ++i) {
        srv_view_t v;
        node(&v, i % 2u != 0u);
        v.node_offs = 7u;
        open(&v);
        const srvn_part_t p = k_part[i % 2u];
        int x = 0, y = 0;
        center(p, 0, &x, &y);
        if (i < 2u) {
            touch(x, y, TOUCH_EVENT_DOWN, 1);
            frames(1.9f);
            ++v.node_offs;
            srvn_screen_set_view(&v, 3000u);
        } else {
            ++v.node_offs;
            srvn_screen_set_view(&v, 3000u);
            srvn_screen_set_view(&v, 3499u);
            touch(x, y, TOUCH_EVENT_DOWN, 1);
            ui_router_tick(DT);
            srvn_screen_set_view(&v, 3500u);
        }
        ui_router_tick(DT);
        CHECK(ui_router_alert() != NULL
              && strcmp(ui_router_alert(), TR(HOLD_NODE_OFF)) == 0);
        frames(UI_HOLD_S + 0.2f);
        touch(x, y, TOUCH_EVENT_UP, 1);
        ui_router_tick(DT);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        srvn_screen_set_view(&v, 3600u);
        hold(p, 0, UI_HOLD_S + 0.1f, 1, true);
        CHECK_EQ(next().kind, p == SRVN_P_RAIL ? SRVN_REQ_RAIL : SRVN_REQ_ARM);
    }
}

/** @brief A press on an OFF: what goes out, and that it goes on the press.
 *  @param p The part.  @param k Its index.  @return the request. */
static srvn_req_t press_off(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    drain();
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    const srvn_req_t r = next();
    touch(x, y, TOUCH_EVENT_UP, 1);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
    return r;
}

/** @brief The view @p v without a frame, as srv_node_view() gives it.
 *  @param v The view.  @param link SRV_LINK_*. */
static void silent(srv_view_t *v, srv_link_t link)
{
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)link;
}

/* Linked and no frame for 500ms: what is on is not known, every OFF acts on
 * the press and goes out, whatever the last frame showed; an ON stays
 * refused.  The node's own display or its app switches a port on without a
 * frame that says so. */
TEST_CASE(an_off_goes_out_while_the_node_is_quiet)
{
    static const struct {
        bool     frame;    /* a frame came on this link */
        bool     on;       /* it showed the rail and S1 on */
        bool     iomcu;    /* it named its IOmcu */
        uint16_t fitted;   /* its ports with a switch */
        uint16_t offs;     /* the ports with an OFF */
    } k[] = {
        { true, true, true, 0x01FEu, 0x01FEu },
        { true, false, true, 0x01FFu, 0x01FFu },   /* all off, then ON there */
        { true, false, true, 0x00F0u, 0x00F0u },
        { true, false, false, 0u, 0x01FFu },
        { true, false, false, 0x00F0u, 0x01FFu },
        { true, false, true, 0u, 0x01FFu },        /* its POWER page not read */
        { false, false, false, 0u, 0x01FFu },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        srv_view_t v;
        node(&v, k[i].on);
        v.f.fitted = k[i].fitted;
        if (!k[i].iomcu) {
            v.f.flags &= (uint16_t)~RCNODE_SF_IOMCU;
        }
        if (!k[i].frame) {
            silent(&v, SRV_LINK_CONNECTING);
        }
        open(&v);
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1600u);
        drain();
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        srvn_req_t r = press_off(SRVN_P_ALL_OFF, 0);
        CHECK(r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == RCNODE_SPT_PORTS);
        r = press_off(SRVN_P_RAIL, 0);
        CHECK(r.kind == SRVN_REQ_RAIL && r.on == 0u);
        CHECK_EQ(press_off(SRVN_P_ARM, 0).kind, SRVN_REQ_SAFE);
        for (int p = 0; p < 9; ++p) {
            const bool off = (k[i].offs & (1u << p)) != 0u;
            CHECK_EQ(sn_is_off(SRVN_P_PORT, p), off);
            if (off) {
                r = press_off(SRVN_P_PORT, p);
                CHECK(r.kind == SRVN_REQ_PORT && r.on == 0u && r.a == 1u << p);
            }
        }
        ui_router_set_alert(NULL);
        hold(SRVN_P_ACTIVE_ON, 0, 2.5f, 1, true);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        ui_router_set_alert(NULL);
        /* The link gone and back: its ports are not known any more. */
        silent(&v, SRV_LINK_CONNECTING);
        srvn_screen_set_view(&v, 1700u);
        CHECK(!sn_is_off(SRVN_P_RAIL, 0));
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1800u);
        CHECK(sn_is_off(SRVN_P_RAIL, 0));
        CHECK(sn_is_off(SRVN_P_PORT, 0));
        CHECK(sn_is_off(SRVN_P_PORT, 8));
    }
}

/* The frames stop under a hold that switches on: it ends, nothing goes. */
TEST_CASE(a_hold_ends_as_the_node_goes_quiet)
{
    static const srvn_part_t k_part[] = { SRVN_P_RAIL, SRVN_P_PORT, SRVN_P_ARM };
    for (size_t i = 0u; i < 3u; ++i) {
        srv_view_t v;
        node(&v, false);
        open(&v);
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        hold(k_part[i], 0, 1.0f, 1, false);
        silent(&v, SRV_LINK_QUIET);
        srvn_screen_set_view(&v, 1600u);
        for (int t = 0; t < 120; ++t) {
            ui_router_tick(DT);
        }
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
        int x = 0, y = 0;
        center(k_part[i], 0, &x, &y);
        touch(x, y, TOUCH_EVENT_UP, 1);
        CHECK_EQ(next().kind, SRVN_REQ_NONE);
    }
}

/* DISARM of a node that was ARMED goes out while it is quiet. */
TEST_CASE(disarm_goes_out_while_the_node_is_quiet)
{
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    silent(&v, SRV_LINK_QUIET);
    srvn_screen_set_view(&v, 1600u);
    CHECK_EQ(press_off(SRVN_P_ARM, 0).kind, SRVN_REQ_SAFE);
}

/* Leaving while the node is quiet sends SAFE as with a fresh frame: for a
 * node whose last frame was ARMED or asked, or with an ARM under way; and
 * for one that sent no frame on this link.  A node last seen SAFE gets none:
 * a SAFE takes the panel's own bench to SAFE too. */
TEST_CASE(leaving_while_the_node_is_quiet_sends_safe_unless_it_was_seen_safe)
{
    static const struct {
        bool    frame;    /* a frame came on this link */
        uint8_t arm;      /* its RCNODE_SRV_* */
        bool    ask;      /* an ARM NODE held before the frames stopped */
        bool    safe;     /* SAFE goes out */
    } k[] = {
        { true, RCNODE_SRV_ARMED, false, true },
        { true, RCNODE_SRV_ARM_ASK, false, true },
        { true, RCNODE_SRV_SAFE, false, false },
        { false, RCNODE_SRV_SAFE, false, false },
        { true, RCNODE_SRV_SAFE, true, true },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int quiet = 0; quiet < 2; ++quiet) {
            srv_view_t v;
            node(&v, false);
            v.f.arm = k[i].arm;
            if (!k[i].frame) {
                silent(&v, SRV_LINK_CONNECTING);
            }
            open(&v);
            if (k[i].ask) {
                hold(SRVN_P_ARM, 0, 2.2f, 1, true);
                CHECK_EQ(next().kind, SRVN_REQ_ARM);
            }
            if (quiet != 0) {
                silent(&v, SRV_LINK_QUIET);
                srvn_screen_set_view(&v, 1600u);
            }
            drain();
            ui_router_goto(SCREEN_SERVO);
            const bool unseen = !k[i].frame && quiet != 0;
            CHECK_EQ(next().kind, k[i].safe || unseen ? SRVN_REQ_SAFE
                                                      : SRVN_REQ_NONE);
        }
    }
    /* The link gone after ARMED: nothing can be sent, nothing is. */
    srv_view_t v;
    node(&v, false);
    v.f.arm = RCNODE_SRV_ARMED;
    open(&v);
    silent(&v, SRV_LINK_CONNECTING);
    srvn_screen_set_view(&v, 1600u);
    ui_router_goto(SCREEN_SERVO);
    CHECK_EQ(next().kind, SRVN_REQ_NONE);
}

/* With no link nothing goes out, and the press on ALL PORTS OFF says so. */
TEST_CASE(an_off_without_a_link_names_the_reason)
{
    static const struct {
        srv_link_t link;
        ui_text_id_t why;
    } k[] = {
        { SRV_LINK_OFF, TX_SVN_NO_NODE },
        { SRV_LINK_NONE, TX_SVN_NO_NODE },
        { SRV_LINK_SCANNING, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_CONNECTING, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_TAKEN, TX_SNODE_LOCK_NO_LINK },
        { SRV_LINK_WAITING, TX_SNODE_LOCK_NO_STATE },
        { SRV_LINK_WRONG, TX_SNODE_LOCK_NO_STATE },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        srv_view_t v;
        node(&v, true);
        open(&v);
        tap_part(SRVN_P_TAB, SRVN_TAB_POWER);
        silent(&v, k[i].link);
        srvn_screen_set_view(&v, 1600u);
        drain();
        static const srvn_part_t k_part[] = { SRVN_P_ALL_OFF, SRVN_P_RAIL,
                                              SRVN_P_PORT };
        for (size_t p = 0u; p < 3u; ++p) {
            ui_router_set_alert(NULL);
            CHECK(!sn_is_off(k_part[p], 0));
            tap_part(k_part[p], 0);
            CHECK_EQ(next().kind, SRVN_REQ_NONE);
            CHECK(ui_router_alert() != NULL);
            CHECK(p != 0u || ui_router_alert() == NULL
                  || strcmp(ui_router_alert(), ui_tr(k[i].why)) == 0);
        }
    }
    ui_router_set_alert(NULL);
}

int main(void)
{
    RUN(an_off_goes_out_while_the_node_is_quiet);
    RUN(a_hold_ends_as_the_node_goes_quiet);
    RUN(disarm_goes_out_while_the_node_is_quiet);
    RUN(leaving_while_the_node_is_quiet_sends_safe_unless_it_was_seen_safe);
    RUN(an_off_without_a_link_names_the_reason);
    RUN(the_queue_keeps_an_off_when_full);
    RUN(offs_are_never_dropped_and_undo_the_ons_queued);
    RUN(all_ports_off_ends_every_port_on_queued_and_owed);
    RUN(an_off_by_another_finger_ends_every_running_on_hold);
    RUN(a_rail_trip_ends_the_running_hold_and_drops_the_queued_ons);
    RUN(a_stop_latched_during_a_hold_ends_it);
    RUN(an_off_pressed_on_the_node_ends_the_holds_of_the_panel);
    return test_summary("srvn_off");
}
