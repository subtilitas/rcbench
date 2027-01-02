/**
 * @file
 * @brief The power node's own settings on the panel (node_cfg_link.h through
 *         pnode_ctl.h) against the scripted host stack and node of pnode_rig.h:
 *         CONFIG, NAME, INA228 ADDRESS and the shunt's sync.
 *
 * The failures this is about: a SHUNT write on link before the node's
 * settings are known, which would overwrite a newer node-side value; an
 * older change that wins over a newer one, either way; a node built
 * before CONFIG that loses its link, its shunt or its name over the new
 * writes; a node that takes CONFIG and sends none holding SHUNT for good;
 * an image kind the update picks by that is not the node's;
 * a write or a take while ARMED; and a name the panel shows that is not
 * the node's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "pnode_rig.h"

#include "bleota.h"

/** @brief NODE SHUNT changed to @p uohm in SETUP now. */
static void set_shunt(rig_t *r, uint16_t uohm)
{
    pnode_cfg_t cfg = r->c.cfg;
    cfg.shunt_uohm = uohm;
    pnode_ctl_config(&r->c, &cfg, r->now);
}

/** @brief NODE SHUNT as the panel started with it: no change seen. */
static void boot_shunt(rig_t *r, uint16_t uohm)
{
    r->c.cfg.shunt_uohm = uohm;
}

/** @brief The view now. */
static pnode_view_t view(const rig_t *r)
{
    pnode_view_t v;
    pnode_ctl_view(&r->c, r->now, &v);
    return v;
}

TEST_CASE(config_is_asked_once_a_link_and_names_the_node)
{
    rig_t r;
    init(&r, true);
    r.info.addr[0] = 0x56u;
    r.info.addr[1] = 0x34u;
    run(&r, 50u);
    CHECK_EQ(r.cfgs, 1u);
    CHECK_EQ(r.cfg_sent, 1u);
    CHECK(ncl_have(&r.c.nc));
    pnode_view_t v = view(&r);
    CHECK(v.have_cfg);
    CHECK_STR_EQ(v.node_name, "rcbench-pwr-3456");
    CHECK_EQ(v.i228_set, RCNODE_I228_AUTO);
    run(&r, 500u);
    CHECK_EQ(r.cfgs, 1u);
    /* SETUP's NAME: written, and the node's answer names it. */
    CHECK_EQ(pnode_ctl_name(&r.c, "XT90 MAIN", false), NCL_REQ_OK);
    run(&r, 10u);
    CHECK_EQ(r.names, 1u);
    v = view(&r);
    CHECK_STR_EQ(v.node_name, "XT90 MAIN");
    /* "" clears it: the default name again. */
    CHECK_EQ(pnode_ctl_name(&r.c, "", false), NCL_REQ_OK);
    run(&r, 10u);
    v = view(&r);
    CHECK_STR_EQ(v.node_name, "rcbench-pwr-3456");
    CHECK_EQ(pnode_ctl_name(&r.c, "lower", false), NCL_REQ_BAD);
    CHECK_EQ(pnode_ctl_name(&r.c, "0123456789ABCDEFG", false), NCL_REQ_BAD);
    /* A new link asks again. */
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, r.tok_conn);
    e.status = 0x213u;
    pnode_ctl_event(&r.c, &e, r.now);
    CHECK(!view(&r).have_cfg);
    run(&r, BLEU_RETRY_MS + 100u);
    CHECK_EQ(r.cfgs, 2u);
    CHECK(view(&r).have_cfg);
}

TEST_CASE(address_auto_and_fixed_go_to_the_node)
{
    rig_t r;
    up(&r, true);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x40u, false), NCL_REQ_OK);
    run(&r, 10u);
    CHECK_EQ(r.i228s, 1u);
    CHECK_EQ(view(&r).i228_set, 0x40u);
    CHECK_EQ(pnode_ctl_i228(&r.c, RCNODE_I228_AUTO, false), NCL_REQ_OK);
    run(&r, 10u);
    CHECK_EQ(view(&r).i228_set, RCNODE_I228_AUTO);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x50u, false), NCL_REQ_BAD);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x3Fu, false), NCL_REQ_BAD);
    CHECK_EQ(r.i228s, 2u);
}

TEST_CASE(an_older_node_keeps_its_link_and_gets_the_shunt_as_before)
{
    rig_t r;
    init(&r, true);
    r.old_node = true;
    run(&r, 50u);
    CHECK_EQ(r.cfgs, 1u);
    CHECK_EQ(r.c.nc.st, NCL_NONE);
    CHECK(r.c.linked);
    CHECK(r.c.info_ok);
    CHECK(!view(&r).have_cfg);
    CHECK_EQ(pnode_ctl_name(&r.c, "X", false), NCL_REQ_UNKNOWN);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x40u, false), NCL_REQ_UNKNOWN);
    /* SHUNT by INFO's rule, as the panel did before CONFIG. */
    set_shunt(&r, 500u);
    run(&r, 20u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 500u);
    run(&r, 500u);
    CHECK_EQ(r.cfgs, 1u);
    CHECK_EQ(r.names, 0u);
    CHECK_EQ(r.c.shunt_refused, 0u);
}

TEST_CASE(shunt_waits_for_config_asked_twice_then_a_silent_node)
{
    rig_t r;
    init(&r, true);
    r.cfg_silent = true;
    boot_shunt(&r, 500u);
    run(&r, 50u);
    CHECK_EQ(r.c.nc.st, NCL_WAIT);
    run(&r, NCL_WAIT_MS + 100u);
    CHECK_EQ(r.cfgs, 2u);             /* asked once more */
    CHECK_EQ(r.shunts, 0u);           /* nothing before the settings */
    run(&r, NCL_WAIT_MS - 300u);
    CHECK_EQ(r.shunts, 0u);
    run(&r, 400u);
    CHECK_EQ(r.c.nc.st, NCL_NONE);
    CHECK_EQ(r.cfgs, 2u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 500u);
}

TEST_CASE(a_lost_config_is_asked_again_and_the_node_change_kept)
{
    /* The node's SETUP set 500; its answer to the first ask is lost. */
    rig_t r;
    init(&r, true);
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 3u;
    r.cfg_mute = 1u;
    run(&r, NCL_WAIT_MS + 200u);
    CHECK_EQ(r.cfgs, 2u);
    CHECK(ncl_have(&r.c.nc));
    CHECK_EQ(r.shunts, 0u);           /* not overwritten */
    CHECK_EQ(view(&r).adopt_uohm, 500u);
    CHECK_EQ(view(&r).adopt_seq, 1u);
}

TEST_CASE(a_late_config_after_the_fallback_decides_again)
{
    /* The node takes both asks and sends nothing in time: INFO's rule
     * writes the panel's 200.  A CONFIG sent before that write arrives
     * late: the node's change of 500, 3s old.  It is decided again,
     * though 200 is the value already sent. */
    rig_t r;
    init(&r, true);
    r.cfg_silent = true;
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 3u;
    run(&r, 2u * NCL_WAIT_MS + 300u);
    CHECK_EQ(r.c.nc.st, NCL_NONE);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.shunt_sent, 200u);
    rcnode_config_t late;
    memset(&late, 0, sizeof late);
    late.flags = RCNODE_CF_SHUNT;
    late.shunt_uohm = 500u;
    late.shunt_agreed = 200u;
    late.shunt_age_s = 3u;
    uint8_t b[RCNODE_PKT_MAX];
    const size_t n = rcnode_enc_config(&late, b, sizeof b);
    notify(&r, b, n);
    run(&r, 20u);
    CHECK_EQ(view(&r).adopt_uohm, 500u);
    CHECK_EQ(view(&r).adopt_seq, 1u);
}

TEST_CASE(the_same_node_value_is_taken_again_after_a_panel_change)
{
    /* The node sets 500 and the panel takes it; the user sets 300 on the
     * panel, which is written; the node sets 500 again and links anew:
     * taken again, not left at 300 against the node's 500. */
    rig_t r;
    init(&r, true);
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 3u;
    run(&r, 50u);
    CHECK_EQ(view(&r).adopt_seq, 1u);
    set_shunt(&r, 500u);              /* the frame task's take */
    run(&r, 50u);
    CHECK_EQ(r.cfg.shunt_agreed, 500u);
    set_shunt(&r, 300u);
    run(&r, 50u);
    CHECK_EQ(r.info.shunt_uohm, 300u);
    CHECK_EQ(r.cfg.shunt_agreed, 300u);
    /* The node's SETUP sets 500 again, 2s before the new link. */
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, r.tok_conn);
    e.status = 0x213u;
    pnode_ctl_event(&r.c, &e, r.now);
    r.cfg_on = false;
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_age_s = 2u;
    r.now += 60000u;                  /* the panel's change, a minute old */
    run(&r, BLEU_RETRY_MS + 100u);
    CHECK_EQ(view(&r).adopt_uohm, 500u);
    CHECK_EQ(view(&r).adopt_seq, 2u);
}

TEST_CASE(a_config_between_windows_counts_no_lost_packet)
{
    rig_t r;
    up(&r, true);
    window(&r, RCNODE_WF_ONLINE);
    window(&r, RCNODE_WF_ONLINE);
    /* The node's CONFIG carries its own seq, not STREAM's. */
    r.cfg.hdr.seq = 77u;
    push_cfg(&r);
    window(&r, RCNODE_WF_ONLINE);
    CHECK_EQ(r.c.m.lost, 0u);
}

TEST_CASE(sync_a_node_change_is_taken_not_overwritten_on_link)
{
    /* The node's SETUP set 500 while the panel kept 200. */
    rig_t r;
    init(&r, true);
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 3u;
    run(&r, 50u);
    CHECK_EQ(r.shunts, 0u);
    pnode_view_t v = view(&r);
    CHECK_EQ(v.adopt_uohm, 500u);
    CHECK_EQ(v.adopt_seq, 1u);
    run(&r, 200u);
    CHECK_EQ(view(&r).adopt_seq, 1u);  /* once a value */
    CHECK_EQ(r.shunts, 0u);
    /* The frame task took it into NODE SHUNT: SHUNT with the same value
     * marks it agreed on the node, and nothing more goes. */
    set_shunt(&r, 500u);
    run(&r, 20u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.cfg.shunt_agreed, 500u);
    CHECK_EQ(r.c.nc.cfg.shunt_agreed, 500u);
    run(&r, 500u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 500u);
}

TEST_CASE(sync_the_node_change_after_a_restart_still_wins_over_an_old_panel)
{
    /* The node changed it before its restart (age not known); the panel
     * holds the value it started with: no change on the panel. */
    rig_t r;
    init(&r, true);
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 750u;
    r.cfg.shunt_agreed = 200u;
    run(&r, 50u);
    CHECK_EQ(r.shunts, 0u);
    CHECK_EQ(view(&r).adopt_uohm, 750u);
}

TEST_CASE(sync_a_panel_change_is_written)
{
    rig_t r;
    up(&r, true);
    set_shunt(&r, 1000u);
    run(&r, 20u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 1000u);
    CHECK_EQ(r.cfg.shunt_agreed, 1000u);
    CHECK_EQ(view(&r).adopt_seq, 0u);
}

TEST_CASE(sync_both_changed_the_later_change_wins)
{
    /* The panel changed at 1000ms, the node 5s before the link at
     * 61,000ms: the node's is the later. */
    rig_t r;
    init(&r, true);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 5u;
    set_shunt(&r, 300u);
    r.now = 61000u;
    run(&r, 50u);
    CHECK_EQ(r.shunts, 0u);
    CHECK_EQ(view(&r).adopt_uohm, 500u);
    /* The panel changed 1s before the link, the node 90s before. */
    init(&r, true);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 90u;
    run(&r, 5u);                      /* linked, not yet asked */
    set_shunt(&r, 300u);
    run(&r, 1000u);
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 300u);
    CHECK_EQ(view(&r).adopt_seq, 0u);
}

TEST_CASE(nothing_changes_while_armed)
{
    rig_t r;
    init(&r, true);
    boot_shunt(&r, 200u);
    r.info.shunt_uohm = 500u;
    r.cfg.shunt_agreed = 200u;
    r.cfg.shunt_age_s = 3u;
    r.armed = true;
    run(&r, 200u);
    /* CONFIG is asked (it changes nothing), the take waits. */
    CHECK_EQ(r.cfgs, 1u);
    CHECK_EQ(view(&r).adopt_seq, 0u);
    CHECK_EQ(pnode_ctl_name(&r.c, "X", true), NCL_REQ_ARMED);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x40u, true), NCL_REQ_ARMED);
    /* A name asked as SAFE (the request's own flag) does not go while
     * the bench is ARMED. */
    CHECK_EQ(pnode_ctl_name(&r.c, "LATER", false), NCL_REQ_OK);
    set_shunt(&r, 900u);
    run(&r, 500u);
    CHECK_EQ(r.names, 0u);
    CHECK_EQ(r.shunts, 0u);
    CHECK_EQ(view(&r).adopt_seq, 0u);
    r.armed = false;
    run(&r, 50u);
    CHECK_EQ(r.names, 1u);
    CHECK_STR_EQ(r.cfg.name, "LATER");
    /* Both changed, the panel's later (just now): written at SAFE. */
    CHECK_EQ(r.shunts, 1u);
    CHECK_EQ(r.c.info_shunt, 900u);
}

TEST_CASE(a_refused_name_is_counted_for_the_band)
{
    rig_t r;
    up(&r, true);
    CHECK_EQ(pnode_ctl_name(&r.c, "OK NAME", false), NCL_REQ_OK);
    /* The node refuses this one (its store full, say). */
    r.old_node = true;
    run(&r, 10u);
    CHECK_EQ(r.names, 1u);
    CHECK_EQ(view(&r).cfg_refused, 1u);
    run(&r, 100u);
    CHECK_EQ(r.names, 1u);
}

TEST_CASE(a_refused_request_and_a_dropped_write_are_counted_for_the_band)
{
    rig_t r;
    init(&r, true);                   /* no link, no CONFIG yet */
    CHECK_EQ(pnode_ctl_name(&r.c, "X", false), NCL_REQ_UNKNOWN);
    pnode_view_t v = view(&r);
    CHECK_EQ(v.cfg_req_no, 1u);
    CHECK_EQ(v.cfg_req_why, NCL_REQ_UNKNOWN);
    run(&r, 50u);
    CHECK_EQ(pnode_ctl_i228(&r.c, 0x40u, true), NCL_REQ_ARMED);
    CHECK_EQ(view(&r).cfg_req_no, 2u);
    CHECK_EQ(view(&r).cfg_req_why, NCL_REQ_ARMED);
    /* Asked while SAFE, held while ARMED, then the link drops: not sent
     * on the next link, and counted. */
    CHECK_EQ(pnode_ctl_name(&r.c, "LATER", false), NCL_REQ_OK);
    r.armed = true;
    run(&r, 50u);
    CHECK_EQ(r.names, 0u);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, r.tok_conn);
    e.status = 0x213u;
    pnode_ctl_event(&r.c, &e, r.now);
    r.cfg_on = false;
    r.armed = false;
    run(&r, BLEU_RETRY_MS + 100u);
    CHECK(view(&r).have_cfg);
    CHECK_EQ(r.names, 0u);
    v = view(&r);
    CHECK_EQ(v.cfg_dropped, 1u);
    CHECK_EQ(v.cfg_req_no, 2u);       /* kept across the link */
}

/* NODE RANGE on a node that keeps it: FINE written, CONFIG echoes it,
 * INFO is read again and the meter calibrates at ADCRANGE 1 (the MATEK at
 * 204.8A); COARSE back to 819.2A. */
TEST_CASE(range_goes_to_a_node_that_keeps_it_and_the_meter_follows)
{
    rig_t r;
    init(&r, true);
    r.cfg.flags |= RCNODE_CF_RANGE;
    r.info.adcrange = rcnode_adcrange_for(RCNODE_RANGE_AUTO, 200u);
    run(&r, 50u);
    pnode_view_t v = view(&r);
    CHECK(v.range_known);
    CHECK_EQ(v.range_set, RCNODE_RANGE_AUTO);
    CHECK_EQ(r.c.m.fs_ua, 819200000);
    const unsigned reads = r.info_reads;
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_FINE, false), NCL_REQ_OK);
    run(&r, 20u);
    CHECK_EQ(r.ranges, 1u);
    CHECK(r.info_reads > reads);
    v = view(&r);
    CHECK_EQ(v.range_set, RCNODE_RANGE_FINE);
    CHECK_EQ(v.adcrange, 1u);
    CHECK_EQ(v.fs_ma, 204800u);
    CHECK(r.c.info_ok);
    CHECK_EQ(r.c.m.cal.adcrange, 1u);
    CHECK_EQ(r.c.m.fs_ua, 204800000);
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_COARSE, false), NCL_REQ_OK);
    run(&r, 20u);
    v = view(&r);
    CHECK_EQ(v.range_set, RCNODE_RANGE_COARSE);
    CHECK_EQ(v.fs_ma, 819200u);
    CHECK_EQ(r.c.m.fs_ua, 819200000);
    /* Refusals: an unknown choice, and any while ARMED. */
    CHECK_EQ(pnode_ctl_range(&r.c, 3u, false), NCL_REQ_BAD);
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_AUTO, true), NCL_REQ_ARMED);
    run(&r, 20u);
    CHECK_EQ(r.ranges, 2u);
}

/* A node built before NODE RANGE: with CONFIG but no RCNODE_CF_RANGE, or
 * without CONFIG at all, the panel sends no RANGE; the node stays at
 * ADCRANGE 1 and NODE INA228 shows that full scale. */
TEST_CASE(range_is_not_sent_to_a_node_built_before_it)
{
    rig_t r;
    up(&r, true);                   /* CONFIG without RCNODE_CF_RANGE */
    pnode_view_t v = view(&r);
    CHECK(v.have_cfg);
    CHECK(!v.range_known);
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_FINE, false),
             NCL_REQ_UNKNOWN);
    run(&r, 50u);
    CHECK_EQ(r.ranges, 0u);
    CHECK_EQ(v.adcrange, 1u);
    CHECK_EQ(v.fs_ma, 204800u);
    init(&r, true);
    r.old_node = true;              /* before CONFIG */
    run(&r, 50u);
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_FINE, false),
             NCL_REQ_UNKNOWN);
    CHECK(!view(&r).range_known);
    CHECK_EQ(r.ranges, 0u);
}

/* The CONFIG echo after a RANGE write the node took is lost (its queue
 * full): the write's own success reads INFO again, so the meter still
 * calibrates at the range the node now runs. */
TEST_CASE(a_lost_config_echo_after_range_still_recalibrates_the_meter)
{
    rig_t r;
    init(&r, true);
    r.cfg.flags |= RCNODE_CF_RANGE;
    r.info.adcrange = rcnode_adcrange_for(RCNODE_RANGE_AUTO, 200u);
    run(&r, 50u);
    CHECK_EQ(r.c.m.fs_ua, 819200000);
    r.cfg_silent = true;            /* every CONFIG from here on is lost */
    CHECK_EQ(pnode_ctl_range(&r.c, RCNODE_RANGE_FINE, false), NCL_REQ_OK);
    run(&r, 50u);
    CHECK_EQ(r.ranges, 1u);
    CHECK_EQ(r.info.adcrange, 1u);
    CHECK(r.c.info_ok);
    CHECK_EQ(r.c.info_range, 1u);
    CHECK_EQ(r.c.m.cal.adcrange, 1u);
    CHECK_EQ(r.c.m.fs_ua, 204800000);
    CHECK_EQ(view(&r).fs_ma, 204800u);
}

/* UPDATES sends a C6 node the image of the kind its CONFIG names
 * (devimg_node_image()): the balance image switched to the power role
 * names BLEOTA_KIND_NODE_BAL.  The kind stays over the update's hold and
 * goes with a node that names none (a build before the kind), with one
 * that takes no CONFIG and with another address. */
TEST_CASE(the_kind_config_names_stays_over_the_hold_and_goes_with_the_node)
{
    rig_t r;
    init(&r, true);
    CHECK_EQ(pnode_ctl_kind(&r.c), 0u);           /* no CONFIG yet */
    r.cfg.flags |= (uint8_t)(BLEOTA_KIND_NODE_BAL << RCNODE_CF_KIND_SHIFT);
    run(&r, 50u);
    CHECK_EQ(pnode_ctl_kind(&r.c), BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(devimg_node_image(devimg_pnode_image(pnode_ctl_board(&r.c)),
                               pnode_ctl_kind(&r.c)), DEVIMG_BAL);
    pnode_ctl_hold(&r.c, true, r.now);
    run(&r, 100u);
    CHECK(!r.c.info_ok);                          /* the link ended */
    CHECK_EQ(pnode_ctl_kind(&r.c), BLEOTA_KIND_NODE_BAL);
    /* Back with a build before the kind: CONFIG names 0, the row's
     * image. */
    r.cfg.flags = RCNODE_CF_SHUNT;
    pnode_ctl_hold(&r.c, false, r.now);
    run(&r, 500u);
    CHECK(r.c.info_ok);
    CHECK_EQ(pnode_ctl_kind(&r.c), 0u);
    CHECK_EQ(devimg_node_image(devimg_pnode_image(pnode_ctl_board(&r.c)),
                               pnode_ctl_kind(&r.c)), DEVIMG_PNODE);
    /* A build before CONFIG after one that named a kind. */
    r.cfg.flags |= (uint8_t)(BLEOTA_KIND_NODE_BAL << RCNODE_CF_KIND_SHIFT);
    pnode_ctl_hold(&r.c, true, r.now);
    run(&r, 100u);
    pnode_ctl_hold(&r.c, false, r.now);
    run(&r, 500u);
    CHECK_EQ(pnode_ctl_kind(&r.c), BLEOTA_KIND_NODE_BAL);
    r.old_node = true;
    pnode_ctl_hold(&r.c, true, r.now);
    run(&r, 100u);
    pnode_ctl_hold(&r.c, false, r.now);
    run(&r, 500u);
    CHECK(r.c.info_ok);
    CHECK_EQ(r.c.nc.st, NCL_NONE);
    CHECK_EQ(pnode_ctl_kind(&r.c), 0u);
    /* Another address. */
    r.old_node = false;
    up(&r, true);
    r.cfg.flags |= (uint8_t)(BLEOTA_KIND_NODE_POWER << RCNODE_CF_KIND_SHIFT);
    run(&r, 50u);
    pnode_ctl_hold(&r.c, true, r.now);
    run(&r, 100u);
    pnode_ctl_hold(&r.c, false, r.now);
    run(&r, 500u);
    CHECK_EQ(pnode_ctl_kind(&r.c), BLEOTA_KIND_NODE_POWER);
    pnode_cfg_t cfg = r.c.cfg;
    memcpy(cfg.addr, "11:22:33:44:55:66 P", sizeof("11:22:33:44:55:66 P"));
    pnode_ctl_config(&r.c, &cfg, r.now);
    CHECK_EQ(pnode_ctl_kind(&r.c), 0u);
    CHECK_EQ(pnode_ctl_kind(NULL), 0u);
}

/* The node's shunt cannot be read: the panel's own goes out by itself, also
 * when it is the default INFO names, and the default is never taken into NODE
 * SHUNT.  While ARMED it waits. */
TEST_CASE(sync_a_node_that_cannot_read_its_shunt_gets_the_panels)
{
    static const uint16_t k_panel[] = { 200u, 500u };
    for (size_t i = 0u; i < sizeof k_panel / sizeof k_panel[0]; ++i) {
        rig_t r;
        init(&r, true);
        boot_shunt(&r, k_panel[i]);
        r.shunt_unread = true;
        r.armed = true;
        run(&r, 50u);
        CHECK_EQ(r.shunts, 0u);
        r.armed = false;
        run(&r, 50u);
        CHECK_EQ(r.shunts, 1u);
        CHECK(!r.shunt_unread);
        CHECK_EQ(r.info.shunt_uohm, k_panel[i]);
        CHECK_EQ(view(&r).adopt_seq, 0u);
        run(&r, 500u);
        CHECK_EQ(r.shunts, 1u);
        CHECK_EQ(r.c.info_shunt, k_panel[i]);
    }
}

/* The node names its factor and direction once a link; a write of both goes
 * in one packet, and its echo is what the view shows. */
TEST_CASE(front_is_asked_once_a_link_and_written_as_one)
{
    rig_t r;
    up(&r, true);
    CHECK_EQ(r.fronts, 1u);
    CHECK_EQ(r.front_sets, 0u);
    pnode_view_t v = view(&r);
    CHECK(v.front_known);
    CHECK(!v.front_old);
    CHECK_EQ(v.factor, RCNODE_FACTOR_ONE);
    CHECK(!v.reversed);
    const uint32_t lost = r.c.m.lost;
    CHECK_EQ(pnode_ctl_front(&r.c, 4030u, true, false), NCL_REQ_OK);
    window(&r, RCNODE_WF_ONLINE);
    run(&r, 20u);
    window(&r, RCNODE_WF_ONLINE);
    CHECK_EQ(r.front_sets, 1u);
    v = view(&r);
    CHECK_EQ(v.factor, 4030u);
    CHECK(v.reversed);
    CHECK_EQ(r.c.m.lost, lost);     /* its seq is no window's */
    /* The panel corrects nothing: a window's values stay the node's. */
    CHECK_EQ(r.c.m.r.last_v_steps, 11100u);
    CHECK_EQ(r.c.m.r.last_i_ua, 10000000);
    /* The node's own SETUP changes it: the packet alone moves the view. */
    r.front.factor = 2000u;
    r.front.flags = 0u;
    push_front(&r);
    v = view(&r);
    CHECK_EQ(v.factor, 2000u);
    CHECK(!v.reversed);
    CHECK_EQ(pnode_ctl_front(&r.c, 999u, true, false), NCL_REQ_BAD);
    CHECK_EQ(pnode_ctl_front(&r.c, 4030u, true, true), NCL_REQ_ARMED);
    CHECK_EQ(pnode_ctl_front(NULL, 4030u, true, false), NCL_REQ_UNKNOWN);
    run(&r, 50u);
    CHECK_EQ(r.front_sets, 1u);
    CHECK_EQ(r.fronts, 2u);
}

/* A node built before FRONT refuses the read: the view says so, nothing is
 * written to it, and it is not asked again on the link. */
TEST_CASE(a_node_built_before_front_is_named_and_gets_no_write)
{
    rig_t r;
    init(&r, true);
    r.front_old = true;
    run(&r, 50u);
    pnode_view_t v = view(&r);
    CHECK(v.have_cfg);
    CHECK(!v.front_known);
    CHECK(v.front_old);
    CHECK_EQ(v.cfg_refused, 0u);        /* the read is no setting refused */
    CHECK_EQ(pnode_ctl_front(&r.c, 4030u, true, false), NCL_REQ_UNKNOWN);
    run(&r, 5000u);
    CHECK_EQ(r.fronts, 1u);
    /* One without CONFIG is not asked at all. */
    init(&r, true);
    r.old_node = true;
    run(&r, 50u);
    v = view(&r);
    CHECK(!v.front_known);
    CHECK(!v.front_old);
    CHECK_EQ(r.fronts, 0u);
}

/* The answer to the read is lost: asked once more after 2000ms, then the node
 * counts as one without it; a packet that still comes is taken. */
TEST_CASE(a_lost_front_is_asked_again_and_a_late_one_taken)
{
    rig_t r;
    init(&r, true);
    r.front_mute = 2u;
    run(&r, 50u);
    CHECK_EQ(r.fronts, 1u);
    CHECK(!view(&r).front_known);
    CHECK(!view(&r).front_old);
    run(&r, NCL_WAIT_MS + 20u);
    CHECK_EQ(r.fronts, 2u);
    CHECK(!view(&r).front_old);
    run(&r, NCL_WAIT_MS + 20u);
    CHECK_EQ(r.fronts, 2u);
    CHECK(view(&r).front_old);
    r.front_on = true;
    push_front(&r);
    CHECK(view(&r).front_known);
    CHECK(!view(&r).front_old);
    /* A packet that does not decode is the node's, and changes nothing. */
    uint8_t b[RCNODE_PWR_FRONT_LEN] = { RCNODE_T_PWR_FRONT };
    b[8] = 1u;
    const uint32_t bad = r.c.m.bad;
    notify(&r, b, sizeof b);
    CHECK_EQ(view(&r).factor, RCNODE_FACTOR_ONE);
    CHECK_EQ(r.c.m.bad, bad);
}

/* Nothing of it while ARMED; a write that waits at the link's end counts for
 * the band and is not sent to the next link. */
TEST_CASE(front_waits_for_safe_and_a_dropped_one_is_counted)
{
    rig_t r;
    init(&r, true);
    r.armed = true;
    run(&r, 50u);
    CHECK_EQ(r.fronts, 0u);
    CHECK(!view(&r).front_known);
    r.armed = false;
    run(&r, 20u);
    CHECK_EQ(r.fronts, 1u);
    CHECK_EQ(pnode_ctl_front(&r.c, 4030u, true, false), NCL_REQ_OK);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, r.tok_conn);
    e.status = 0x208u;
    pnode_ctl_event(&r.c, &e, r.now);
    run(&r, 3000u);
    CHECK_EQ(view(&r).cfg_dropped, 1u);
    CHECK_EQ(r.front_sets, 0u);
}

/* A window of a node that cannot read its factor is a reading that is missing
 * for a setting, as with the address. */
TEST_CASE(a_node_without_a_readable_factor_reads_as_a_setting_not_readable)
{
    rig_t r;
    up(&r, true);
    r.front.factor = RCNODE_FACTOR_NONE;
    push_front(&r);
    rcnode_pwr_win_t w;
    memset(&w, 0, sizeof w);
    w.hdr.seq = r.seq++;
    w.flags = RCNODE_WF_NO_FRONT;
    w.i_max = RCNODE_I_NONE;
    w.v_min = RCNODE_V_NONE;
    uint8_t b[RCNODE_PKT_MAX];
    const size_t len = rcnode_enc_pwr_win(&w, b, sizeof b);
    notify(&r, b, len);
    CHECK_EQ(view(&r).link, PNODE_LINK_UNREAD);
    CHECK(view(&r).front_known);
    CHECK_EQ(view(&r).factor, RCNODE_FACTOR_NONE);
    CHECK_EQ(pnode_ctl_front(&r.c, 4030u, true, false), NCL_REQ_OK);
    run(&r, 20u);
    window(&r, RCNODE_WF_ONLINE);
    CHECK_EQ(view(&r).link, PNODE_LINK_UP);
}

int main(void)
{
    RUN(config_is_asked_once_a_link_and_names_the_node);
    RUN(address_auto_and_fixed_go_to_the_node);
    RUN(an_older_node_keeps_its_link_and_gets_the_shunt_as_before);
    RUN(shunt_waits_for_config_asked_twice_then_a_silent_node);
    RUN(a_lost_config_is_asked_again_and_the_node_change_kept);
    RUN(a_late_config_after_the_fallback_decides_again);
    RUN(the_same_node_value_is_taken_again_after_a_panel_change);
    RUN(a_config_between_windows_counts_no_lost_packet);
    RUN(a_refused_request_and_a_dropped_write_are_counted_for_the_band);
    RUN(sync_a_node_change_is_taken_not_overwritten_on_link);
    RUN(sync_the_node_change_after_a_restart_still_wins_over_an_old_panel);
    RUN(sync_a_panel_change_is_written);
    RUN(sync_both_changed_the_later_change_wins);
    RUN(nothing_changes_while_armed);
    RUN(a_refused_name_is_counted_for_the_band);
    RUN(range_goes_to_a_node_that_keeps_it_and_the_meter_follows);
    RUN(range_is_not_sent_to_a_node_built_before_it);
    RUN(a_lost_config_echo_after_range_still_recalibrates_the_meter);
    RUN(front_is_asked_once_a_link_and_written_as_one);
    RUN(a_node_built_before_front_is_named_and_gets_no_write);
    RUN(a_lost_front_is_asked_again_and_a_late_one_taken);
    RUN(front_waits_for_safe_and_a_dropped_one_is_counted);
    RUN(a_node_without_a_readable_factor_reads_as_a_setting_not_readable);
    RUN(the_kind_config_names_stays_over_the_hold_and_goes_with_the_node);
    RUN(sync_a_node_that_cannot_read_its_shunt_gets_the_panels);
    return test_summary("pnode_cfg");
}
