/**
 * @file
 * @brief The servo node's screen without hardware: the bindings
 *        (firmware/node/main/node_srv_bind.c), the model, traces, layout
 *        and texts (node_srv_view.c) and the drawing (node_srv_draw.c).
 *
 * The failures this is about: a tile or the graph off the mock-up's
 * geometry for some count of active channels, an inactive channel drawn or
 * an active one missing, a port without power shown with a voltage, a
 * throttle drawn as a servo, a text running out of its tile, a trace fed
 * twice from one window, and a peak that does not reset.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "link_pages.h"
#include "node_srv_bind.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "node_srv_spl.h"
#include "node_srv_touch.h"
#include "node_srv_view.h"
#include "rcnode.h"

/** @brief A canvas for the drawing tests. */
static gfx_color_t s_fb[NSS_W * NSS_H];

/**
 * @brief A view of board 3 as the IOmcu starts it (every SOURCE BENCH),
 *        taken and answering, every page read, SAFE, every port on, slot k
 *        bound as a servo PWM to output k for the first @p n outputs,
 *        each with a window.
 * @param v Receives it.
 * @param n Active outputs, 0 to 9.
 */
static void board3(node_srv_view_t *v, unsigned n)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = 3u;
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.accepted = true;
    v->identity[LINK_ID_HARDWARE] = 3u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    v->power[LINK_PW_PORT_ON] = LINK_PW_PORT_ALL;
    v->supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    v->supply[LINK_SP_V_MV] = 6000u;
    v->win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v->win_a[LINK_SX_WINDOW] = 1u;
    v->need_rows = node_srv_screen_rows(3u, 41u, 0u);
    v->read_rows = v->need_rows;
    v->prog[LINK_PG_COUNT] = 4u;
    for (unsigned q = 0; q < 4u; ++q) {
        v->prog[LINK_PG_REG(q, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        v->prog[LINK_PG_FUNC(q)] = LINK_PG_FN_NONE;
    }
    for (unsigned k = 0; k < 9u; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;   /* the IOmcu's start */
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    for (unsigned k = 0; k < n; ++k) {
        uint16_t *r = &v->outputs[k * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        r[LINK_OS_PIN] = (uint16_t)(16u + 2u * k);
        r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        r[LINK_OS_RATE_HZ] = 50u;
        v->pass[LINK_PA_OUT_US(k)] = (uint16_t)(1400u + 10u * k);
        uint16_t *page = k < 6u ? v->win_a : v->win_b;
        const unsigned e = k % 6u;
        page[LINK_SX_E(e, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE;
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MA)] = (uint16_t)(100u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MAX_MA)] = (uint16_t)(300u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MV)] = 6020u;
    }
}

/**
 * @brief Bind slot @p s to a pin.
 * @param v The view.  @param s The slot.  @param drv LINK_DRIVER_*.
 * @param pin The GPIO.  @param ch The first channel.  @param rate RATE_HZ.
 */
static void bind(node_srv_view_t *v, unsigned s, unsigned drv, unsigned pin,
                 unsigned ch, unsigned rate)
{
    uint16_t *r = &v->outputs[s * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER] = (uint16_t)drv;
    r[LINK_OS_PIN] = (uint16_t)pin;
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, 1u);
    r[LINK_OS_RATE_HZ] = (uint16_t)rate;
}

/* ------------------------------------------------------------- layout */

TEST_CASE(the_graph_and_tiles_follow_the_mockup_for_0_to_9_active)
{
    for (unsigned n = 0; n <= 9u; ++n) {
        const gfx_rect_t g = nss_graph_rect(n);
        const gfx_rect_t a = nss_tiles_rect(n);
        CHECK_EQ(g.x, 4);
        CHECK_EQ(g.y, 26);
        CHECK_EQ(g.w, 312);
        const int gh = n <= 3u ? 144 : n <= 6u ? 123 : 80;
        CHECK_EQ(g.h, gh);
        CHECK_EQ(a.y, g.y + g.h + 4);
        CHECK_EQ(a.y + a.h, 236);
        for (unsigned i = 0; i < n; ++i) {
            const gfx_rect_t r = nss_tile_rect(n, i);
            CHECK_EQ(r.h, n <= 3u ? 62 : 40);
            CHECK(r.y >= a.y);
            CHECK(r.y + r.h <= 236);
            CHECK(r.x >= 4);
            CHECK(r.x + r.w <= 316);
            if (n >= 3u) {
                CHECK_EQ(r.w, 102);
                CHECK_EQ(r.x, 4 + 105 * (int)(i % 3u));
                CHECK_EQ(r.y, a.y + (int)(i / 3u) * (40 + 3));
            }
            /* The tile's center hits it; tiles never overlap. */
            CHECK_EQ(nss_hit_tile(n, r.x + r.w / 2, r.y + r.h / 2), (int)i);
            for (unsigned j = 0; j < i; ++j) {
                gfx_rect_t o;
                CHECK(!gfx_rect_intersect(r, nss_tile_rect(n, j), &o));
            }
        }
        CHECK(gfx_rect_empty(nss_tile_rect(n, n)));
    }
    CHECK_EQ(nss_tile_rect(1u, 0u).w, 312);
    CHECK_EQ(nss_tile_rect(2u, 0u).w, 154);
    CHECK_EQ(nss_tile_rect(2u, 1u).w, 155);
    CHECK_EQ(nss_tile_rect(2u, 1u).x, 161);
    CHECK_EQ(nss_tile_rect(3u, 2u).x + nss_tile_rect(3u, 2u).w, 316);
    /* The gaps between tiles and the graph hit nothing. */
    CHECK_EQ(nss_hit_tile(2u, 159, 200), -1);
    CHECK_EQ(nss_hit_tile(6u, 50, 194), -1);
    CHECK_EQ(nss_hit_tile(9u, 50, 60), -1);
    CHECK_EQ(nss_hit_tile(0u, 50, 200), -1);
}

TEST_CASE(the_scale_grows_with_the_largest_current)
{
    CHECK_EQ(nss_scale_ma(0), 1000);
    CHECK_EQ(nss_scale_ma(1000), 1000);
    CHECK_EQ(nss_scale_ma(1001), 2000);
    CHECK_EQ(nss_scale_ma(2999), 3000);
    CHECK_EQ(nss_scale_ma(3001), 5000);
    CHECK_EQ(nss_scale_ma(29999), 30000);
    CHECK_EQ(nss_scale_ma(45000), 30000);
}

TEST_CASE(the_formats_have_no_space_before_the_unit)
{
    char b[16];
    CHECK_EQ(nss_fmt_us(1497u, b, sizeof b), 6u);
    CHECK_STR_EQ(b, "1497us");
    (void)nss_fmt_us(0u, b, sizeof b);
    CHECK_STR_EQ(b, "--");
    (void)nss_fmt_a(420, b, sizeof b);
    CHECK_STR_EQ(b, "0.42A");
    (void)nss_fmt_a(-50, b, sizeof b);
    CHECK_STR_EQ(b, "-0.05A");
    (void)nss_fmt_a(9994, b, sizeof b);
    CHECK_STR_EQ(b, "9.99A");
    (void)nss_fmt_a(9995, b, sizeof b);
    CHECK_STR_EQ(b, "10.0A");
    (void)nss_fmt_a(123456, b, sizeof b);
    CHECK_STR_EQ(b, "123A");
    (void)nss_fmt_a(5000000, b, sizeof b);
    CHECK_STR_EQ(b, "999A");
    (void)nss_fmt_v(6020u, b, sizeof b);
    CHECK_STR_EQ(b, "6.02V");
    (void)nss_fmt_v(8400u, b, sizeof b);
    CHECK_STR_EQ(b, "8.40V");
    (void)nss_fmt_v(200000u, b, sizeof b);
    CHECK_STR_EQ(b, "99.99V");
    CHECK_EQ(nss_fmt_v(1u, b, 4u), 0u);
    CHECK_EQ(nss_fmt_a(1, NULL, 8u), 0u);
}

/* -------------------------------------------------------------- model */

TEST_CASE(only_active_channels_have_a_tile)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m;
    nss_trace_init(&t);
    board3(&v, 9u);
    v.outputs[1u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;   /* S2 unbound */
    v.pass[LINK_PA_SOURCE(4)] = LINK_PA_SRC_PASS;
    memset(&m, 0, sizeof m);
    m.view = -1;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_OK);
    CHECK_EQ(m.n, 8u);
    CHECK_EQ(m.ch[0].k, 0u);
    CHECK_EQ(m.ch[1].k, 2u);         /* S2 is not bound: the tiles close up */
    CHECK_EQ(m.ch[3].k, 4u);
    CHECK_EQ(m.ch[3].src, NSS_SRC_PASS);
    CHECK_EQ(m.ch[0].src, NSS_SRC_BENCH);
    CHECK_EQ(m.ch[0].gpio, 16u);
    CHECK_EQ(m.ch[1].gpio, 20u);
    CHECK_EQ(m.ch[0].out_us, 1400u);
    CHECK_EQ(m.ch[0].ma, 100);
    CHECK_EQ(m.ch[0].mv, 6020u);
    CHECK(!m.ch[0].pwr_off);
    /* The sum of the active channels' currents, S2's left out. */
    CHECK_EQ(m.top_ma, 100 + 300 + 400 + 500 + 600 + 700 + 800 + 900);
    CHECK(m.top_ok);
    CHECK_EQ(m.top_mv, 6000u);
    /* No active channel. */
    board3(&v, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.n, 0u);
    CHECK_EQ(m.data, NSS_DATA_OK);
}

TEST_CASE(a_port_without_power_shows_pwr_off)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 3u);
    v.power[LINK_PW_PORT_ON] = 0x0005u;   /* S2 off */
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.ch[0].pwr_off);
    CHECK(m.ch[1].pwr_off);
    CHECK(!m.ch[2].pwr_off);
    v.power[LINK_PW_PORT_ON] = 0u;        /* the rail off: every port */
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    for (unsigned i = 0; i < m.n; ++i) {
        CHECK(m.ch[i].pwr_off);
    }
}

TEST_CASE(a_throttle_shows_its_protocol_throttle_and_speed)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 3u);
    bind(&v, 2u, LINK_DRIVER_DSHOT, 20u, 2u, 600u);          /* S3 */
    v.outputs[0u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    bind(&v, 9u, LINK_DRIVER_DSHOT_BIDIR, 16u, 1u, 300u);    /* S1, a HI slot */
    v.throttle = 4200u;
    v.bench[LINK_BN_FLAGS] = LINK_BN_RPM_OK;
    v.bench[LINK_BN_RPM] = 12340u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ch[2].src, NSS_SRC_THROTTLE);
    CHECK_STR_EQ(m.ch[2].proto, "D600");
    CHECK_EQ(m.ch[2].thr_pct, 42u);
    CHECK(m.ch[2].rpm_ok);
    CHECK_EQ(m.ch[2].rpm, 12340u);
    CHECK_EQ(m.ch[0].src, NSS_SRC_THROTTLE);
    CHECK_STR_EQ(m.ch[0].proto, "BD300");
    CHECK_EQ(m.ch[1].src, NSS_SRC_BENCH);
    /* A throttle's current is not in the total. */
    CHECK_EQ(m.top_ma, 200);
    /* PASS-THROUGH wins over a binding. */
    v.pass[LINK_PA_SOURCE(2)] = LINK_PA_SRC_PASS;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ch[2].src, NSS_SRC_PASS);
    /* A PWM slot is a throttle when its channel's ROLE is. */
    nsb_out_t o[NSB_OUTS];
    memset(v.outputs, 0, sizeof v.outputs);
    bind(&v, 1u, LINK_DRIVER_PWM, 22u, 5u, 50u);            /* S4 */
    v.chan_cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    nsb_outputs(3u, v.outputs, v.chan_cfg, true, o);
    CHECK(o[3].throttle);
    CHECK_EQ(nsb_throttles(o), 1u << 3);
    /* Before CHAN_CFG is read its zeros are no ROLE: no throttle. */
    nsb_outputs(3u, v.outputs, v.chan_cfg, false, o);
    CHECK(!o[3].throttle);
    CHECK(!nsb_cfg_read(1u << NODE_SRV_ROW_CHAN_CFG));
    CHECK(nsb_cfg_read((1u << NODE_SRV_ROW_CHAN_CFG) | (1u << NODE_SRV_ROW_CHAN_CFG_HI)));
    v.chan_cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    nsb_outputs(3u, v.outputs, v.chan_cfg, true, o);
    CHECK(!o[3].throttle);
    CHECK_EQ(nsb_throttles(o), 0u);
    char b[8];
    CHECK_EQ(nsb_proto(&o[3], b, sizeof b), 3u);
    CHECK_STR_EQ(b, "PWM");
    CHECK_EQ(nsb_proto(&o[0], b, sizeof b), 0u);
    /* Every DShot rate as written, 1200 included. */
    static const struct { uint8_t drv; uint16_t rate; const char *want; } k_p[] = {
        { LINK_DRIVER_DSHOT, 150u, "D150" },   { LINK_DRIVER_DSHOT, 300u, "D300" },
        { LINK_DRIVER_DSHOT, 600u, "D600" },   { LINK_DRIVER_DSHOT, 1200u, "D1200" },
        { LINK_DRIVER_DSHOT_BIDIR, 150u, "BD150" },
        { LINK_DRIVER_DSHOT_BIDIR, 600u, "BD600" },
        { LINK_DRIVER_DSHOT_BIDIR, 1200u, "BD1200" },
        { LINK_DRIVER_DSHOT_BIDIR, 65535u, "BD65535" },
        { LINK_DRIVER_PPM, 50u, "PPM" },
    };
    for (size_t i = 0; i < sizeof k_p / sizeof k_p[0]; ++i) {
        const nsb_out_t q = { k_p[i].drv, 0u, k_p[i].rate, true };
        char pb[8];
        CHECK(nsb_proto(&q, pb, sizeof pb) > 0u);
        CHECK_STR_EQ(pb, k_p[i].want);
    }
}

TEST_CASE(the_iomcus_start_state_shows_no_active_output)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 0u);                  /* every SOURCE BENCH, nothing bound */
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_OK);
    CHECK_EQ(m.n, 0u);
    /* A programming port with a function on S3's pin: active. */
    v.prog[LINK_PG_REG(1, LINK_PG_PIN)] = 20u;
    v.prog[LINK_PG_FUNC(1)] = LINK_PG_FN_SERVO_PWM;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.n, 1u);
    CHECK_EQ(m.ch[0].k, 2u);
    CHECK_EQ(m.ch[0].src, NSS_SRC_PROG);
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 1u << 2);
    /* Refused (blocked by another port): PIN and FUNC stay, no pin held. */
    v.prog[LINK_PG_FLAGS] = LINK_PG_F_REFUSED(1);
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.n, 0u);
    v.prog[LINK_PG_FLAGS] = LINK_PG_F_BOUND(1);
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 1u << 2);
    /* FUNC NONE, or a pin off the outputs: not. */
    v.prog[LINK_PG_FUNC(1)] = LINK_PG_FN_NONE;
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 0u);
    v.prog[LINK_PG_FUNC(1)] = LINK_PG_FN_DSHOT600;
    v.prog[LINK_PG_REG(1, LINK_PG_PIN)] = 17u;              /* IN1 */
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 0u);
    v.prog[LINK_PG_REG(1, LINK_PG_PIN)] = 32u;
    v.prog[LINK_PG_COUNT] = 9u;                             /* past the page */
    CHECK_EQ(nsb_prog_outputs(3u, v.prog), 1u << 8);
    /* PASS-THROUGH alone is active. */
    v.prog[LINK_PG_FUNC(1)] = LINK_PG_FN_NONE;
    v.pass[LINK_PA_SOURCE(6)] = LINK_PA_SRC_PASS;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.n, 1u);
    CHECK_EQ(m.ch[0].k, 6u);
}

TEST_CASE(nothing_is_drawn_until_every_page_is_read_after_an_identity)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 3u);
    v.throttle = 5000u;
    node_srv_view_forget(&v, node_srv_screen_rows(3u, 41u, 0u));
    CHECK_EQ(v.outputs[LINK_OS_DRIVER], 0u);
    CHECK_EQ(v.power[LINK_PW_PORT_ON], 0u);
    CHECK_EQ(v.read_rows, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    CHECK_EQ(m.n, 0u);
    /* Every row but one read: still waiting. */
    const uint32_t need = node_srv_screen_rows(3u, 41u, 0u);
    CHECK((need & (1u << NODE_SRV_ROW_PASS)) != 0u);
    CHECK((need & (1u << NODE_SRV_ROW_PROG)) != 0u);
    CHECK((need & (1u << NODE_SRV_ROW_BENCH)) == 0u);
    CHECK((need & (1u << NODE_SRV_ROW_CONTROL)) == 0u);
    CHECK((node_srv_screen_rows(4u, LINK_MINOR_RSN9_RAIL, 0u) & (1u << NODE_SRV_ROW_CHANNELS)) != 0u);
    CHECK((node_srv_screen_rows(4u, LINK_MINOR_RSN9_RAIL, 0u) & (1u << NODE_SRV_ROW_PASS)) == 0u);
    v.read_rows = need & ~(1u << NODE_SRV_ROW_CHAN_CFG_HI);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    v.read_rows = need;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_OK);
    CHECK_EQ(m.n, 0u);               /* the pages read 0: nothing bound */
}

TEST_CASE(while_the_pages_wait_the_rail_button_offers_rail_off_or_nothing)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 3u);
    v.power[LINK_PW_RAIL] = 1u;
    node_srv_view_forget(&v, node_srv_screen_rows(3u, 41u, 0u));
    /* After an IDENTITY, POWER unread: RAIL OFF. */
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    CHECK(m.rail_asked);
    /* POWER read, RAIL 0: no action. */
    v.read_rows = 1u << NODE_SRV_ROW_POWER;
    v.power[LINK_PW_RAIL] = 0u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.rail_asked);
    /* RAIL 1, or the IOmcu lost with RAIL last read 1: RAIL OFF. */
    v.power[LINK_PW_RAIL] = 1u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(m.rail_asked);
    v.pol.iomcu_lost = true;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_LOST);
    CHECK(m.rail_asked);
}

TEST_CASE(board_4_takes_its_active_channels_from_the_slots)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 0u);
    v.board = 4u;
    v.identity[LINK_ID_HARDWARE] = 4u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
    v.power[LINK_PW_RAIL_V_MV] = 5020u;
    /* SOURCE on PASS means nothing on board 4. */
    v.pass[LINK_PA_SOURCE(0)] = LINK_PA_SRC_BENCH;
    bind(&v, 0u, LINK_DRIVER_PWM, 20u, 0u, 50u);   /* S1 on board 4 is GPIO 20 */
    bind(&v, 1u, LINK_DRIVER_PWM, 30u, 1u, 50u);   /* S8 */
    v.channels[1] = 500u;
    v.chan_cfg[1u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1000u;
    v.chan_cfg[1u * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2000u;
    v.chan_cfg[1u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    v.chan_cfg[0u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.n, 2u);
    CHECK_EQ(m.ch[0].k, 0u);
    CHECK_EQ(m.ch[0].gpio, 20u);
    CHECK_EQ(m.ch[1].k, 7u);
    CHECK_EQ(m.ch[1].src, NSS_SRC_BENCH);
    /* No capture: the commanded pulse while ARMED only. */
    CHECK_EQ(m.ch[1].out_us, 0u);
    v.pol.arm = NODE_SRV_ARMED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.pill, NSS_PILL_ARMED);
    CHECK_EQ(m.ch[1].out_us, 1500u);
    CHECK(m.top_ok);
    CHECK_EQ(m.top_mv, 5020u);
    /* The pulse of a command past the span is the endpoint. */
    v.channels[1] = 4000u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ch[1].out_us, 2000u);
    CHECK_EQ(nsb_pin(4u, 9u), 0xFFu);
    CHECK_EQ(nsb_pin(2u, 0u), 0xFFu);
    CHECK_EQ(nsb_pin(3u, 8u), 32u);
}

TEST_CASE(board_4_from_4_46_passes_through_and_measures)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 0u);
    v.board = 4u;
    v.identity[LINK_ID_HARDWARE] = 4u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_PASS;
    v.power[LINK_PW_RAIL_V_MV] = 5020u;
    v.need_rows = node_srv_screen_rows(4u, LINK_MINOR_RSN9_PASS, 0u);
    v.read_rows = v.need_rows;
    CHECK((v.need_rows & (1u << NODE_SRV_ROW_PASS)) != 0u);
    CHECK((v.need_rows & (1u << NODE_SRV_ROW_PASS_STAT)) != 0u);
    CHECK((v.need_rows & (1u << NODE_SRV_ROW_CHANNELS)) == 0u);
    /* S1 (GPIO 20) on PASS-THROUGH, its input lost; S8 a bound slot. */
    v.pass[LINK_PA_SOURCE(0)] = LINK_PA_SRC_PASS;
    v.pass[LINK_PA_IN_US(0)] = 1480u;
    v.pass[LINK_PA_OUT_US(0)] = 1480u;
    v.pass[LINK_PA_LOST] = 1u << 0;
    v.pass_stat[LINK_PT_PERIOD0] = 20000u;
    v.pass_stat[LINK_PT_MISSED0] = 2u;
    bind(&v, 0u, LINK_DRIVER_PWM, 30u, 0u, 50u);   /* S8 */
    v.chan_cfg[0u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    v.pass[LINK_PA_OUT_US(7)] = 1500u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(m.measured);
    CHECK_EQ(m.n, 2u);
    CHECK_EQ(m.ch[0].k, 0u);
    CHECK_EQ(m.ch[0].gpio, 20u);
    CHECK_EQ(m.ch[0].src, NSS_SRC_PASS);
    CHECK(m.ch[0].rx_lost);
    CHECK_EQ(m.ch[0].in_us, 1480u);
    CHECK_EQ(m.ch[0].period_us, 20000u);
    CHECK_EQ(m.ch[0].missed, 2u);
    /* S8's pulse is the captured one, SAFE or ARMED. */
    CHECK_EQ(m.ch[1].k, 7u);
    CHECK_EQ(m.ch[1].src, NSS_SRC_BENCH);
    CHECK_EQ(m.ch[1].out_us, 1500u);
    /* The rsn9 console image: 4.46, PASS answered BAD_PAGE.  The page
     * reads 0 and is no data: no PT tile, no measured pulse. */
    v.absent_rows = 1u << NODE_SRV_ROW_PASS;
    memset(v.pass, 0, sizeof v.pass);
    v.pass[LINK_PA_SOURCE(0)] = LINK_PA_SRC_PASS;   /* even if it read so */
    v.need_rows = node_srv_screen_rows(4u, LINK_MINOR_RSN9_PASS, v.absent_rows);
    CHECK((v.need_rows & (1u << NODE_SRV_ROW_CHANNELS)) != 0u);
    CHECK((v.need_rows & (1u << NODE_SRV_ROW_PASS)) == 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);          /* CHANNELS not read yet */
    v.read_rows |= v.need_rows;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.measured);
    CHECK_EQ(m.n, 1u);
    CHECK_EQ(m.ch[0].k, 7u);
    CHECK_EQ(m.ch[0].out_us, 0u);             /* SAFE: no commanded pulse */
    v.channels[0] = 500u;
    v.chan_cfg[0u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1000u;
    v.chan_cfg[0u * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2000u;
    v.pol.arm = NODE_SRV_ARMED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ch[0].out_us, 1500u);          /* the commanded pulse */
    v.pol.arm = 0;
    v.absent_rows = 0u;
    v.pass[LINK_PA_SOURCE(0)] = LINK_PA_SRC_BENCH;
    /* The same pages from a board 4 before 4.46: SOURCE means nothing. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.measured);
    CHECK_EQ(m.n, 1u);
    CHECK_EQ(m.ch[0].k, 7u);
    CHECK_EQ(m.ch[0].out_us, 0u);
}

TEST_CASE(the_band_names_the_link_and_the_state)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 1u);
    nss_build(&m, &v, &t, RCNODE_LANG_DE);
    CHECK_EQ(m.link, NSS_LINK_LINKED);
    CHECK_EQ(m.lang, RCNODE_LANG_DE);
    CHECK_EQ(m.pill, NSS_PILL_SAFE);
    v.status[LINK_ST_STATE] = LINK_STATE_FAILSAFE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.pill, NSS_PILL_FAILSAFE);
    v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.pill, NSS_PILL_ARMED);
    v.status[LINK_ST_STATE] = LINK_STATE_IDLE;
    /* Without a panel the language is English whatever the last LANG. */
    v.pol.panel = NODE_SRV_STANDALONE;
    nss_build(&m, &v, &t, RCNODE_LANG_DE);
    CHECK_EQ(m.link, NSS_LINK_STANDALONE);
    CHECK_EQ(m.lang, RCNODE_LANG_EN);
    v.pol.panel = NODE_SRV_PANEL_LOST;
    nss_build(&m, &v, &t, RCNODE_LANG_DE);
    CHECK_EQ(m.link, NSS_LINK_PANEL_LOST);
    CHECK_EQ(m.lang, RCNODE_LANG_EN);
    v.pol.panel = NODE_SRV_STOPPED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.link, NSS_LINK_STOP);
    /* The IOmcu lost: no tiles, whatever the pages last held. */
    v.pol.iomcu_lost = true;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.link, NSS_LINK_IOMCU_LOST);
    CHECK_EQ(m.data, NSS_DATA_LOST);
    CHECK_EQ(m.n, 0u);
    v.pol.iomcu_lost = false;
    v.linked = false;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    CHECK_EQ(m.n, 0u);
}

TEST_CASE(the_channel_view_falls_back_when_its_output_goes_off)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = 2 };
    nss_trace_init(&t);
    board3(&v, 3u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.view, 2);
    v.outputs[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.view, -1);
}

/* ------------------------------------------------------------- traces */

TEST_CASE(a_trace_takes_each_window_once_and_peaks_reset)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    board3(&v, 2u);
    CHECK(nss_trace_take(&t, &v));
    CHECK(!nss_trace_take(&t, &v));          /* the same window */
    CHECK_EQ(t.count, 1u);
    CHECK_EQ(nss_trace_at(&t, 1u, 0u), 200);
    CHECK_EQ(t.peak[1], 600);
    v.win_a[LINK_SX_WINDOW] = 2u;
    v.win_a[LINK_SX_E(1, LINK_SX_E_MAX_MA)] = 450u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.peak[1], 600);                /* the highest stays */
    nss_trace_reset_peaks(&t);
    CHECK_EQ(t.peak[1], 0);
    v.win_a[LINK_SX_WINDOW] = 3u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.peak[1], 450);
    /* No window closed yet: nothing taken. */
    v.win_a[LINK_SX_FLAGS] = 0u;
    v.win_a[LINK_SX_WINDOW] = 4u;
    CHECK(!nss_trace_take(&t, &v));
    /* The ring holds 200, oldest first, across its wrap. */
    v.win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    for (unsigned i = 0; i < 250u; ++i) {
        v.win_a[LINK_SX_WINDOW] = (uint16_t)(100u + i);
        v.win_a[LINK_SX_E(0, LINK_SX_E_MEAN_MA)] = (uint16_t)i;
        CHECK(nss_trace_take(&t, &v));
    }
    CHECK_EQ(t.count, NSS_TRACE_N);
    CHECK_EQ(nss_trace_at(&t, 0u, 0u), 50);
    CHECK_EQ(nss_trace_at(&t, 0u, NSS_TRACE_N - 1u), 249);
    CHECK_EQ(nss_trace_at(&t, 9u, 0u), 0);
    CHECK_EQ(nss_trace_at(&t, 0u, NSS_TRACE_N), 0);
    /* A negative mean, signed. */
    v.win_a[LINK_SX_WINDOW] = 7u;
    v.win_a[LINK_SX_E(0, LINK_SX_E_MEAN_MA)] = (uint16_t)-30;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(nss_trace_at(&t, 0u, NSS_TRACE_N - 1u), -30);
}

/* ------------------------------------------------------------ drawing */

/** @brief The inks of the last render. */
static gfx_rect_t s_ink[256];
/** @brief Their count. */
static int s_inks;

/** @brief gfx_text_watch_fn: keep each ink.  @param c Unused.
 *  @param ink Where a string shows. */
static void watch(const gfx_canvas_t *c, gfx_rect_t ink)
{
    (void)c;
    if (s_inks < (int)(sizeof s_ink / sizeof s_ink[0])) {
        s_ink[s_inks++] = ink;
    }
}

/**
 * @brief Whether a box lies inside another.
 * @param in The inner.  @param out The outer.
 * @return true when it does.
 */
static bool inside(gfx_rect_t in, gfx_rect_t out)
{
    return in.x >= out.x && in.y >= out.y && in.x + in.w <= out.x + out.w
           && in.y + in.h <= out.y + out.h;
}

/**
 * @brief Render @p m whole and check every string: inside the band, the
 *        graph or a tile, and no two overlapping.
 * @param m The model.  @param t The traces.
 */
static void check_fit(const nss_model_t *m, const nss_trace_t *t)
{
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    s_inks = 0;
    gfx_text_watch(watch);
    CHECK(nss_render(&d, &c, m, t) > 0);
    gfx_text_watch(NULL);
    CHECK(s_inks > 0);
    for (int i = 0; i < s_inks; ++i) {
        bool ok = inside(s_ink[i], gfx_rect_make(0, 0, NSS_W, NSS_BAND_H))
                  || inside(s_ink[i], nss_graph_rect(m->n))
                  || (m->view >= 0 && inside(s_ink[i], gfx_rect_make(0, NSS_BAND_H, NSS_W,
                                                                     NSS_H - NSS_BAND_H)));
        if (m->view < 0) {
            ok = ok || inside(s_ink[i], nss_tiles_rect(m->n));
            for (unsigned k = 0; k < m->n; ++k) {
                ok = ok || inside(s_ink[i], nss_tile_rect(m->n, k));
            }
        }
        CHECK(ok);
        for (int j = 0; j < i; ++j) {
            gfx_rect_t o;
            CHECK(!gfx_rect_intersect(s_ink[i], s_ink[j], &o));
        }
    }
    /* The same model again draws nothing. */
    CHECK_EQ(nss_render(&d, &c, m, t), 0);
}

TEST_CASE(the_arm_card_fits_in_both_languages_and_covers_the_screen)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    static const uint16_t k_roles[] = { LINK_ARM_ALL, LINK_ARM_THROTTLE,
                                        LINK_ARM_SURFACE, LINK_ARM_ROLES };
    const gfx_rect_t card = gfx_rect_make(NSS_GX, NSS_GY, NSS_GW, NSS_H - NSS_GY - NSS_FOOT);
    for (int lang = 0; lang <= 1; ++lang) {
        for (unsigned r = 0u; r < 4u; ++r) {
            for (int rail = 0; rail <= 1; ++rail) {
                board3(&v, 6u);
                v.ask.open = true;
                v.ask.seq = 3u;
                v.ask.roles = k_roles[r];
                memset(v.ask.addr, 0xA5, sizeof v.ask.addr);
                v.ask_left_s = 10u;
                v.power[LINK_PW_RAIL] = (uint16_t)rail;
                nss_model_t m = { .view = 2 };
                nss_build(&m, &v, &t, (uint8_t)lang);
                CHECK(m.ask);
                CHECK_EQ(m.ask_seq, 3u);
                CHECK_EQ(m.rail_asked, rail != 0);
                gfx_canvas_t c;
                nss_view_t d;
                gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
                nss_view_init(&d);
                s_inks = 0;
                gfx_text_watch(watch);
                CHECK(nss_render(&d, &c, &m, &t) > 0);
                gfx_text_watch(NULL);
                CHECK(s_inks >= 5);
                for (int i = 0; i < s_inks; ++i) {
                    CHECK(inside(s_ink[i], gfx_rect_make(0, 0, NSS_W, NSS_BAND_H))
                          || inside(s_ink[i], card));
                    for (int j = 0; j < i; ++j) {
                        gfx_rect_t o;
                        CHECK(!gfx_rect_intersect(s_ink[i], s_ink[j], &o));
                    }
                }
                /* The countdown redraws the card, and only that. */
                CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
                m.ask_left_s = 9u;
                CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
            }
        }
    }
    /* The card closed: the screen as it was, the channel view kept. */
    v.ask.open = false;
    nss_model_t m = { .view = -1 };
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.ask);
}

TEST_CASE(every_string_fits_for_0_to_9_active_in_both_languages)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (int lang = 0; lang <= 1; ++lang) {
        for (unsigned n = 0; n <= 9u; ++n) {
            nss_model_t m = { .view = -1 };
            board3(&v, n);
            /* The widest texts: negative currents over 10A, PWR OFF, RX
             * LOST, a bidirectional DShot throttle at full speed. */
            for (unsigned k = 0; k < n; ++k) {
                uint16_t *page = k < 6u ? v.win_a : v.win_b;
                page[LINK_SX_E(k % 6u, LINK_SX_E_MEAN_MA)] = (uint16_t)-12345;
                page[LINK_SX_E(k % 6u, LINK_SX_E_MAX_MA)] = 32000u;
            }
            if (n >= 2u) {
                v.power[LINK_PW_PORT_ON] = 0x1FEu;
                v.pass[LINK_PA_SOURCE(1)] = LINK_PA_SRC_PASS;
                v.pass[LINK_PA_LOST] = 0x0002u;
            }
            if (n >= 3u) {
                bind(&v, 2u, LINK_DRIVER_DSHOT_BIDIR, 20u, 2u, 600u);
                v.throttle = 10000u;
                v.bench[LINK_BN_FLAGS] = LINK_BN_RPM_OK;
                v.bench[LINK_BN_RPM] = 65535u;
            }
            v.pol.panel = NODE_SRV_LINKED;
            (void)nss_trace_take(&t, &v);
            nss_build(&m, &v, &t, lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN);
            check_fit(&m, &t);
            m.hold_pm = 600u;
            check_fit(&m, &t);
            m.hold_pm = 0u;
            if (n > 0u) {
                for (unsigned i = 0; i < n; ++i) {
                    m.view = (int8_t)m.ch[i].k;
                    check_fit(&m, &t);
                }
            }
        }
        /* The tile area's words. */
        nss_model_t m = { .view = -1 };
        board3(&v, 0u);
        v.pol.iomcu_lost = true;
        v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
        nss_build(&m, &v, &t, lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN);
        check_fit(&m, &t);
        v.pol.iomcu_lost = false;
        v.linked = false;
        nss_build(&m, &v, &t, lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN);
        check_fit(&m, &t);
    }
}

TEST_CASE(a_throttle_tile_without_port_power_fits_for_every_protocol)
{
    static const struct { uint8_t drv; uint16_t rate; } k_p[] = {
        { LINK_DRIVER_DSHOT, 150u }, { LINK_DRIVER_DSHOT, 300u },
        { LINK_DRIVER_DSHOT, 600u }, { LINK_DRIVER_DSHOT, 1200u },
        { LINK_DRIVER_DSHOT_BIDIR, 150u }, { LINK_DRIVER_DSHOT_BIDIR, 300u },
        { LINK_DRIVER_DSHOT_BIDIR, 600u }, { LINK_DRIVER_DSHOT_BIDIR, 1200u },
        { LINK_DRIVER_PPM, 50u }, { LINK_DRIVER_PWM, 490u },
    };
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (int lang = 0; lang <= 1; ++lang) {
        for (unsigned n = 3u; n <= 9u; n += 6u) {
            for (size_t i = 0; i < sizeof k_p / sizeof k_p[0]; ++i) {
                nss_model_t m = { .view = -1 };
                board3(&v, n);
                /* Every output a throttle on this protocol, every port held
                 * off (a throttle's port gets no power). */
                for (unsigned k = 0; k < n; ++k) {
                    bind(&v, k, k_p[i].drv, 16u + 2u * k, k, k_p[i].rate);
                    v.chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
                }
                v.power[LINK_PW_PORT_ON] = 0u;
                v.throttle = 10000u;
                v.bench[LINK_BN_FLAGS] = LINK_BN_RPM_OK;
                v.bench[LINK_BN_RPM] = 65535u;
                nss_build(&m, &v, &t, lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN);
                CHECK_EQ(m.n, n);
                CHECK_EQ(m.ch[n - 1u].src, NSS_SRC_THROTTLE);
                CHECK(m.ch[0].pwr_off);
                check_fit(&m, &t);
            }
        }
    }
}

TEST_CASE(windows_the_poll_skipped_are_counted_and_held)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    board3(&v, 1u);
    v.win_a[LINK_SX_WINDOW] = 10u;
    CHECK(nss_trace_take(&t, &v));
    v.win_a[LINK_SX_WINDOW] = 11u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.skipped, 0u);
    CHECK_EQ(t.count, 2u);
    /* 3 windows not read: 12, 13 and 14. */
    v.win_a[LINK_SX_WINDOW] = 15u;
    v.win_a[LINK_SX_E(0, LINK_SX_E_MEAN_MA)] = 700u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.skipped, 3u);
    CHECK_EQ(t.count, 6u);
    CHECK_EQ(nss_trace_at(&t, 0u, 2u), 700);
    CHECK_EQ(nss_trace_at(&t, 0u, 5u), 700);
    /* Across the number's wrap. */
    v.win_a[LINK_SX_WINDOW] = 0xFFFFu;
    nss_trace_init(&t);
    CHECK(nss_trace_take(&t, &v));
    v.win_a[LINK_SX_WINDOW] = 1u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.skipped, 1u);
    /* A long gap fills the ring at most once. */
    v.win_a[LINK_SX_WINDOW] = 5000u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.count, NSS_TRACE_N);
    nss_trace_reset_peaks(&t);
    CHECK_EQ(t.skipped, 0u);
    /* A new IDENTITY: the restarted IOmcu counts from 1 again, no gap. */
    v.win_a[LINK_SX_WINDOW] = 6000u;
    CHECK(nss_trace_take(&t, &v));
    node_srv_view_forget(&v, 0u);
    board3(&v, 1u);                  /* the pages read again */
    v.id_gen = 1u;
    v.win_a[LINK_SX_WINDOW] = 2u;
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(t.skipped, 0u);
    CHECK_EQ(t.count, 1u);
    CHECK_EQ(t.peak[0], 300);
    /* The channel view counts them beside PEAK. */
    nss_model_t m = { .view = 0 };
    t.skipped = 12u;
    nss_build(&m, &v, &t, RCNODE_LANG_DE);
    CHECK_EQ(m.skipped, 12u);
    check_fit(&m, &t);
}

TEST_CASE(the_rail_strip_buttons_and_notes_fit_in_both_languages)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (int lang = 0; lang <= 1; ++lang) {
        const uint8_t L = lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN;
        for (unsigned n = 1; n <= 9u; n += 4u) {
            nss_model_t m = { .view = -1 };
            board3(&v, n);
            v.board = 4u;
            v.identity[LINK_ID_HARDWARE] = 4u;
            v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
            /* The longest reason with a port, the rail on at its top. */
            v.power[LINK_PW_STATE] = LINK_PW_STATE_FAULT;
            v.power[LINK_PW_REASON] = 20u;    /* PORT SWITCHES NOT FITTED */
            v.power[LINK_PW_RAIL_V_MV] = 8400u;
            v.power[LINK_PW_VIN_MV] = 20000u;
            v.power[LINK_PW_FITTED] = LINK_PW_PORT_ALL;
            for (unsigned k = 0; k < n; ++k) {
                bind(&v, k, LINK_DRIVER_PWM, nsb_pin(4u, k), k, 50u);
            }
            v.pw_result = NODE_SRV_PWR_NACK;
            v.pw_nack = LINK_NACK_BAD_VALUE;
            v.pw_what = NODE_SRV_PW_RAIL;
            nss_build(&m, &v, &t, L);
            CHECK_EQ(m.n, n);
            CHECK_EQ(m.rail, NSR_FAULT);
            CHECK_STR_EQ(m.rail_why, "PORT SWITCHES NOT FITTED");
            (void)nsr_note_text(&v, m.lang, m.note, sizeof m.note);
            check_fit(&m, &t);
            v.power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
            v.power[LINK_PW_REASON] = 0u;
            v.power[LINK_PW_RAIL] = 1u;
            v.power[LINK_PW_PORT_WANT] = 0x0001u;
            nss_build(&m, &v, &t, L);
            CHECK_EQ(m.rail, NSR_ON);
            CHECK(m.rail_asked);
            CHECK(m.vin_ok);
            m.hold_on = NSS_HOLD_RAIL;
            m.hold_pm = 500u;
            check_fit(&m, &t);
            /* The channel views: PORT OFF on S1, HOLD 2s: PORT ON on the
             * rest, NO PORT SWITCH without one. */
            for (unsigned i = 0; i < n; ++i) {
                m.view = (int8_t)m.ch[i].k;
                m.hold_on = NSS_HOLD_PORT;
                check_fit(&m, &t);
            }
            v.power[LINK_PW_FITTED] = 0u;
            nss_build(&m, &v, &t, L);
            CHECK(!m.ch[0].sw);
            check_fit(&m, &t);
        }
    }
}

TEST_CASE(every_refusal_note_fits_the_band_in_both_languages)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    static const struct { uint8_t result, why, nack; uint16_t what; } k_n[] = {
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_NO_PANEL, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_STOP, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_NO_IOMCU, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_OFF_OWED, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_NO_SUPPLY, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_SUPPLY_UNSET, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_REFUSED, NODE_SRV_PW_ON_BUSY, 0u, 1u << 2 },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_NOT_ARMED, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_BAD_VALUE, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_BUSY, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_BAD_VALUE, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_BAD_VALUE, 1u << 8 },
        { NODE_SRV_PWR_NACK, 0u, LINK_NACK_BAD_PAGE, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_NO_ANSWER, 0u, 0u, NODE_SRV_PW_RAIL },
        { NODE_SRV_PWR_TIMEOUT, 0u, 0u, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY },
        { NODE_SRV_PWR_SUPPLY_OFF, 0u, 0u, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY },
        { NODE_SRV_PWR_PORTS_OFF, 0u, LINK_NACK_BAD_VALUE, 1u << 8 },
        { NODE_SRV_PWR_ALL_OFF, 0u, LINK_NACK_BUSY, NODE_SRV_PW_RAIL },
    };
    for (int lang = 0; lang <= 1; ++lang) {
        for (size_t i = 0; i < sizeof k_n / sizeof k_n[0]; ++i) {
            nss_model_t m = { .view = -1 };
            board3(&v, 3u);
            v.beat = true;
            v.supply[LINK_SP_SET_MV] = 20000u;
            v.pw_result = k_n[i].result;
            v.pw_why = k_n[i].why;
            v.pw_nack = k_n[i].nack;
            v.pw_what = k_n[i].what;
            nss_build(&m, &v, &t, lang == 1 ? RCNODE_LANG_DE : RCNODE_LANG_EN);
            CHECK(nsr_note_text(&v, m.lang, m.note, sizeof m.note) > 0u);
            check_fit(&m, &t);
        }
    }
}

TEST_CASE(board_3s_rail_shows_its_pd_mini_and_trip_words)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    board3(&v, 2u);
    v.power[LINK_PW_RAIL] = 1u;
    v.supply[LINK_SP_VIN_MV] = 15000u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.rail, NSR_ON);
    CHECK_STR_EQ(m.rail_why, "PD MINI OFF");   /* RAIL 1 with the PD mini off */
    CHECK(m.rail_mv_ok);
    CHECK_EQ(m.rail_mv, 6000u);
    CHECK_EQ(m.vin_mv, 15000u);
    CHECK(m.on_ok);
    v.supply[LINK_SP_FLAGS] = LINK_SP_ONLINE | LINK_SP_ON;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_STR_EQ(m.rail_why, "");
    v.power[LINK_PW_RAIL] = 0u;
    v.power[LINK_PW_TRIPPED] = LINK_PW_TRIP_CF(4);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.rail, NSR_FAULT);
    CHECK_STR_EQ(m.rail_why, "OVERCURRENT S5");
    check_fit(&m, &t);
    /* The screen's RAIL ON under way: STARTING, and RAIL OFF offered. */
    v.power[LINK_PW_TRIPPED] = 0u;
    v.supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    v.pw_rail_busy = true;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.rail, NSR_STARTING);
    CHECK(m.rail_asked);
    CHECK_STR_EQ(m.rail_why, "");              /* no PD MINI OFF while starting */
    check_fit(&m, &t);
    /* The PD mini the screen switched on, RAIL cleared by the IOmcu: OFF. */
    v.pw_rail_busy = false;
    v.pw_sup_mine = true;
    v.supply[LINK_SP_OUTPUT] = 1u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.rail, NSR_OFF);
    CHECK(m.rail_asked);
    v.supply[LINK_SP_OUTPUT] = 0u;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.rail_asked);
    v.pw_sup_mine = false;
    /* Without a panel the ON buttons are grey; the node refuses them. */
    v.pol.accepted = false;   /* a central's KEEPALIVE without a held ARM */
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.on_ok);
    v.pol.accepted = true;
    v.pol.panel = NODE_SRV_STANDALONE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.on_ok);
    /* The model keeps the note and the hold's target across a build. */
    m.hold_on = NSS_HOLD_RAIL;
    (void)snprintf(m.note, sizeof m.note, "REFUSED: NO PANEL");
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.hold_on, NSS_HOLD_RAIL);
    CHECK_STR_EQ(m.note, "REFUSED: NO PANEL");
}

TEST_CASE(the_splash_lasts_10s_with_a_menu_button_of_200_by_52)
{
    nss_model_t m = { .view = -1 };
    m.data = NSS_DATA_OK;
    nsp_start(&m, 5000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    const gfx_rect_t b = nsp_btn_rect();
    CHECK_EQ(b.x, 60);
    CHECK_EQ(b.y, 164);
    CHECK_EQ(b.w, 200);
    CHECK_EQ(b.h, 52);
    CHECK_EQ(m.ui.splash_w, NSS_W);
    /* The bar shortens with the time; the page stays until 10s. */
    CHECK(!nsp_step(&m, 5000u));
    CHECK(nsp_step(&m, 7500u));
    CHECK_EQ(m.ui.splash_w, 240);
    CHECK(!nsp_step(&m, 7500u));                 /* the same px */
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nsp_step(&m, 14999u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nsp_step(&m, 15000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
    CHECK(!nsp_step(&m, 16000u));                /* off the splash: nothing */
    /* A clock that wraps inside the 10s does not end it early. */
    nsp_start(&m, 0xFFFFF000u);
    CHECK(nsp_step(&m, 0xFFFFF800u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nsp_step(&m, 0xFFFFF000u + 4000u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nsp_step(&m, 0xFFFFF000u + 10000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
}

TEST_CASE(a_panel_linking_does_not_end_the_splash_but_a_live_output_does)
{
    nss_model_t m = { .view = -1 };
    m.data = NSS_DATA_OK;
    nsp_start(&m, 0u);
    m.link = NSS_LINK_LINKED;
    (void)nsp_step(&m, 1000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    /* While the IOmcu's pages wait, rail_asked reads true: no end. */
    m.data = NSS_DATA_WAIT;
    m.rail_asked = true;
    (void)nsp_step(&m, 2000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    /* Read, and the rail on: the overview, with RAIL OFF at hand. */
    m.data = NSS_DATA_OK;
    CHECK(nsp_step(&m, 3000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
    nsp_start(&m, 0u);
    m.rail_asked = false;
    m.ports_on = true;
    CHECK(nsp_step(&m, 100u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
}

TEST_CASE(a_tap_on_the_splash_button_opens_menu_with_or_without_a_link)
{
    for (int linked = 0; linked < 2; ++linked) {
        nss_model_t m = { .view = -1 };
        m.link = linked ? NSS_LINK_LINKED : NSS_LINK_STANDALONE;
        nsp_start(&m, 0u);
        const gfx_rect_t b = nsp_btn_rect();
        int k = -1;
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, b.x + b.w / 2, b.y + b.h / 2, &k), NSS_ACT_GO);
        CHECK_EQ(k, NSS_PG_MENU);
        /* Only a tap: not the press, a hold, a drag or a tap beside it. */
        CHECK_EQ(nss_act(&m, NSS_EV_PRESS, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_HOLD, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_DRAG, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, b.x - NSS_ZONE_PAD - 1, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, 10, 10, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_hold_on(&m, b.x + 5, b.y + 5), NSS_HOLD_NONE);
    }
}

TEST_CASE(an_open_menu_stays_open_while_a_central_links_or_leaves)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    nss_model_t m = { .view = -1 };
    board3(&v, 2u);
    m.ui.page = NSS_PG_BOND;
    v.pol.panel = NODE_SRV_STANDALONE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
    v.pol.panel = NODE_SRV_LINKED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
    v.pol.panel = NODE_SRV_PANEL_LOST;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
}

TEST_CASE(the_splash_draws_whole_then_only_its_bar_and_names_the_role)
{
    nss_trace_t t;
    nss_trace_init(&t);
    nss_model_t m = { .view = -1 };
    (void)snprintf(m.ui.name, sizeof m.ui.name, "rcbench-srv-1A2B");
    (void)snprintf(m.ui.fw, sizeof m.ui.fw, "0.24.1-rc4");
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    nsp_start(&m, 0u);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    /* The bar alone moves; the button does not. */
    const gfx_rect_t b = nsp_btn_rect();
    const gfx_color_t face = s_fb[(b.y + 3) * NSS_W + b.x + 3];
    const gfx_color_t bar = s_fb[(NUI_BAR_Y + 2) * NSS_W + NSS_W - 3];
    CHECK(nsp_step(&m, 1000u));
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK(s_fb[(NUI_BAR_Y + 2) * NSS_W + NSS_W - 3] != bar);
    CHECK_EQ(s_fb[(b.y + 3) * NSS_W + b.x + 3], face);
    /* The role and the button word, both languages. */
    CHECK_STR_EQ(nss_text(NSS_T_ROLE, RCNODE_LANG_EN), "SERVO NODE");
    CHECK_STR_EQ(nss_text(NSS_T_ROLE, RCNODE_LANG_DE), "SERVO-MODUL");
    CHECK_STR_EQ(nss_text(NSS_T_MENU, RCNODE_LANG_DE), "MENÜ");
    CHECK_STR_EQ(nss_text(NSS_T_BACK, RCNODE_LANG_DE), "ZURÜCK");
    /* The splash ends: the overview draws whole. */
    m.ui.page = NSS_PG_MAIN;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 3);
    /* The ARM card covers the splash and the splash comes back under it. */
    nsp_start(&m, 0u);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    m.ask = true;
    CHECK(nss_render(&d, &c, &m, &t) >= 2);
    m.ask = false;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
}

TEST_CASE(a_render_draws_only_the_part_that_changed)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    gfx_canvas_t c;
    nss_view_t d;
    nss_trace_init(&t);
    board3(&v, 4u);
    (void)nss_trace_take(&t, &v);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 3);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    m.hold_pm = 500u;                         /* no hold's bar off a button */
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    v.win_a[LINK_SX_WINDOW] = 9u;             /* a new sample: the graph */
    CHECK(nss_trace_take(&t, &v));
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    m.ch[0].out_us = 1999u;                   /* a tile's text */
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    m.hold_pm = 0u;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    /* The overview has no button in the band: the title starts at x 8. */
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    /* MENU over the overview: whole; back: whole. */
    m.ui.page = NSS_PG_MENU;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 2);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    m.ui.page = NSS_PG_MAIN;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 3);
    m.view = (int8_t)m.ch[1].k;               /* the channel view, whole */
    CHECK_EQ(nss_render(&d, &c, &m, &t), 2);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    /* BACK shows pressed in the body alone, from the press to the release. */
    const gfx_rect_t back = nss_back_rect();
    const gfx_color_t key = s_fb[(back.y + 3) * NSS_W + back.x + 4];
    m.ui.back_down = true;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK(s_fb[(back.y + 3) * NSS_W + back.x + 4] != key);
    m.ui.back_down = false;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK_EQ(s_fb[(back.y + 3) * NSS_W + back.x + 4], key);
    CHECK(nss_trace_color(0u) != nss_trace_color(8u));
    CHECK_STR_EQ(nss_text(NSS_T_COUNT, RCNODE_LANG_EN), "");
    CHECK_STR_EQ(nss_text(NSS_T_PWR_OFF, 9u), "PWR OFF");
}

int main(void)
{
    RUN(the_graph_and_tiles_follow_the_mockup_for_0_to_9_active);
    RUN(the_scale_grows_with_the_largest_current);
    RUN(the_formats_have_no_space_before_the_unit);
    RUN(only_active_channels_have_a_tile);
    RUN(the_iomcus_start_state_shows_no_active_output);
    RUN(nothing_is_drawn_until_every_page_is_read_after_an_identity);
    RUN(while_the_pages_wait_the_rail_button_offers_rail_off_or_nothing);
    RUN(a_port_without_power_shows_pwr_off);
    RUN(a_throttle_shows_its_protocol_throttle_and_speed);
    RUN(board_4_takes_its_active_channels_from_the_slots);
    RUN(board_4_from_4_46_passes_through_and_measures);
    RUN(the_band_names_the_link_and_the_state);
    RUN(the_channel_view_falls_back_when_its_output_goes_off);
    RUN(a_trace_takes_each_window_once_and_peaks_reset);
    RUN(every_string_fits_for_0_to_9_active_in_both_languages);
    RUN(the_arm_card_fits_in_both_languages_and_covers_the_screen);
    RUN(a_throttle_tile_without_port_power_fits_for_every_protocol);
    RUN(windows_the_poll_skipped_are_counted_and_held);
    RUN(the_rail_strip_buttons_and_notes_fit_in_both_languages);
    RUN(every_refusal_note_fits_the_band_in_both_languages);
    RUN(board_3s_rail_shows_its_pd_mini_and_trip_words);
    RUN(the_splash_lasts_10s_with_a_menu_button_of_200_by_52);
    RUN(a_panel_linking_does_not_end_the_splash_but_a_live_output_does);
    RUN(a_tap_on_the_splash_button_opens_menu_with_or_without_a_link);
    RUN(an_open_menu_stays_open_while_a_central_links_or_leaves);
    RUN(the_splash_draws_whole_then_only_its_bar_and_names_the_role);
    RUN(a_render_draws_only_the_part_that_changed);
    return test_summary("node_srv_view");
}
