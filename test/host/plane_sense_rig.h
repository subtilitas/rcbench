/**
 * @file
 * @brief The sensors of a batch's bench (plane_batch_run_rig.h) as the
 *        panel has them: the INA3221 and the AS5600 on a modelled I2C bus,
 *        the IOmcu's schedule and pages, the panel's links to them, the
 *        meter's choice and the alert on the band.
 *
 * The rig's own windows and angles are off (ra_mute).  Of the panel, the
 * polls of panel_services.c and panel_sense.c every 50ms and the hand-over
 * of panel_frame.c every 20ms are written out here: those files need
 * ESP-IDF.  The touches and the ticks go through the router.  An exchange
 * takes no time.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

static void bs_ms(void);
#define BP_EACH_MS() bs_ms()

#include "plane_batch_run_rig.h"

#include "fake_ina.h"
#include "link_page_ids.h"
#include "link_pages_sense_map.h"
#include "link_version.h"
#include "outputs.h"
#include "sense_link.h"
#include "sense_map.h"
#include "sense_map_link.h"
#include "sense_page.h"
#include "sense_svc.h"
#include "servo_source.h"
#include "ui_alert_slot.h"

/** @brief The two ends of the sensors. */
static struct {
    bool             on;        /**< the sensors run                      */
    fake_bus_t       bus;       /**< the parts on the wire                */
    fake_part_t     *ina;       /**< the INA3221 at 0x40                  */
    fake_part_t     *enc;       /**< the AS5600                           */
    uint64_t         us;        /**< the IOmcu's clock                    */
    sense_svc_t      svc;       /**< its core 1                           */
    sense_snap_t     snap;      /**< what that read                       */
    outputs_t        out;       /**< its bank, for the pages' checks      */
    sense_page_t     page;      /**< its pages                            */
    sense_link_t     sl;        /**< the panel's end of SENSE             */
    sense_map_link_t ml;        /**< the panel's end of SENSE_MAP         */
    servo_source_t   src;       /**< the rail's meter                     */
    int              source;    /**< ANGLE SOURCE as last looked           */
    bool             enc_said;  /**< an angle or none was handed over     */
    bool             enc_was;   /**< it was an angle                      */
    uint16_t         enc_n;     /**< its sample's number                  */
    ui_alert_slot_t  slot;      /**< the control task's alert             */
    ui_alert_band_t  band;      /**< the same on the band                 */
    unsigned         silent;    /**< times the AS5600 was said silent     */
    unsigned         setups;    /**< maps the page took                   */
} bs;

/** @brief The IOmcu's clock.  @param ctx Not used.  @return it, us */
static uint64_t bs_now_us(void *ctx)
{
    (void)ctx;
    return bs.us;
}

/** @brief The bus closed, or cleared.  @param ctx Not used. */
static void bs_nothing(void *ctx)
{
    (void)ctx;
}

/** @brief The bus opened.  @param ctx Not used.  @param sda Its SDA.
 *  @param scl Its SCL.  @return true for two pins */
static bool bs_open_bus(void *ctx, uint8_t sda, uint8_t scl)
{
    (void)ctx;
    return sda != scl;
}

/** @brief An address asked.  @param ctx The bus.  @param addr It.
 *  @return SENSE_OK where a part answers */
static sense_err_t bs_ask(void *ctx, uint8_t addr)
{
    return fake_find(ctx, addr) != NULL ? SENSE_OK : SENSE_NACK;
}

/** @brief The set-ups as the settings stand (publish_sense()). */
static void bs_want(void)
{
    settings_sensors_map_t m;
    settings_sensors_map(&m);
    const sense_setup_t w = {
        .i3221 = m.one_on, .as5600 = settings_get_bool(SET_ENC_EN),
        .sda = (int8_t)settings_get_int(SET_SENSE_SDA),
        .scl = (int8_t)settings_get_int(SET_SENSE_SCL),
        .i228_addr = 0x45u, .i228_uohm = 200u, .i228_max_da = 2048u,
        .i3221_addr = m.one_addr, .i3221_dmohm = m.one_dmohm,
        .i3221_ch = m.one_ch, .i3221_parts = m.parts,
        .i3221_unwatched = m.fast == LINK_SM_FAST_NONE,
        .i3221_fast_off_ch1 = m.fast != LINK_SM_FAST_NONE && m.fast % 3u != 0u,
    };
    sense_map_want_t mw = { .dark = m.dark, .nobus = w.sda < 0 || w.scl < 0 };
    memcpy(mw.regs, m.regs, sizeof(mw.regs));
    sense_map_link_want(&bs.ml, &mw, g_rig.ms);
    sense_link_want(&bs.sl, &w, g_rig.ms);
}

/** @brief sense_map_service().  @param idle The bench is SAFE. */
static void bs_map_poll(bool idle)
{
    for (int k = 0; k < 11; ++k) {
        sense_map_link_op_t op;
        const bool may = idle && !sense_map_link_waits_for_pins(&bs.ml, &bs.sl);
        if (!sense_map_link_next(&bs.ml, g_rig.ms, may, &op)) {
            break;
        }
        uint16_t regs[LINK_SM_COUNT] = { 0u };
        int res = SENSE_MAP_LINK_ACK;
        if (op.write) {
            const uint8_t nack = sense_map_write(&bs.page, op.off, op.n,
                                                 op.regs, &bs.out, 0u);
            res = nack != 0u ? (int)nack : res;
        } else {
            sense_map_read(&bs.page, op.off, op.n, regs);
        }
        sense_map_link_done(&bs.ml, res, op.write ? NULL : regs, g_rig.ms);
        /* A map's last frame is taken. */
        bs.setups += op.write && sense_map_link_held(&bs.ml) ? 1u : 0u;
    }
    sense_link_set_map(&bs.sl, sense_map_link_page(&bs.ml));
    sense_link_set_map_held(&bs.sl, sense_map_link_held(&bs.ml));
    if (sense_map_link_take_reread(&bs.ml)) {
        sense_link_reread(&bs.sl);
    }
}

/** @brief One request of sense_link_service() as the IOmcu answers it.
 *  @param op The request.  @param regs Receives what is read.
 *  @return SENSE_LINK_ACK or the refusal */
static int bs_exchange(const sense_link_op_t *op, uint16_t *regs)
{
    if (op->write) {
        const uint8_t nack = sense_page_write(&bs.page, op->off, op->n,
                                              op->regs, &bs.out, 0u);
        return nack != 0u ? (int)nack : SENSE_LINK_ACK;
    }
    if (op->page == LINK_PAGE_SENSE) {
        sense_page_read(&bs.page, op->off, op->n, regs);
    } else if (op->page == LINK_PAGE_SERVO_WIN) {
        sense_win_read(&bs.page, op->off, op->n, regs);
    } else if (op->page == LINK_PAGE_SERVO_SENSE) {
        sense_servo_read(&bs.page, op->off, op->n, regs);
    }
    return SENSE_LINK_ACK;
}

/** @brief sense_link_alerts(): one event into a free slot, and an alert
 *         that is over taken back. */
static void bs_alerts(void)
{
    static uint32_t s_gen;
    if (s_gen != 0u
        && !sense_link_event_stands(&bs.sl, SENSE_LINK_EV_ENC_SILENT)) {
        ui_alert_slot_withdraw(&bs.slot, s_gen);
        s_gen = 0u;
    }
    if (bs.slot.pending) {
        return;
    }
    const uint32_t event = sense_link_event(&bs.sl, g_rig.ms);
    if (event == SENSE_LINK_EV_ENC_SILENT) {
        s_gen = ui_alert_slot_post(&bs.slot, TR(ALERT_ENC_SILENT));
        ++bs.silent;
    } else if (event != 0u) {
        T_FAIL("sensor event %08x", (unsigned)event);
    }
}

/** @brief enc_queue(), with panel_frame.c's hand-over. */
static void bs_encoder(void)
{
    sense_link_enc_t e;
    servo_test_enc_t q = { .taken_ms = g_rig.ms };
    const int src = settings_get_int(SET_ANGLE_SOURCE);
    if (src != bs.source) {
        /* Another source's state at once: none before its first reading. */
        bs.source = src;
        bs.enc_said = false;
        servo_screen_encoder(&q);
    }
    if (src != (int)SERVO_ANGLE_AS5600) {
        return;
    }
    if (sense_link_enc(&bs.sl, g_rig.ms, &e)) {
        if (bs.enc_said && bs.enc_was && e.samples == bs.enc_n) {
            return;
        }
        q = (servo_test_enc_t){ .valid = true, .raw = e.raw,
                                .still_ms = e.still_ms,
                                .taken_ms = e.taken_ms };
        bs.enc_n = e.samples;
    } else if (bs.enc_said && !bs.enc_was) {
        return;
    }
    bs.enc_said = true;
    bs.enc_was = q.valid;
    servo_screen_encoder(&q);
}

/** @brief The control task's poll of the sensors. */
static void bs_poll(void)
{
    const bool idle = !ra.armed;
    bs_want();
    bs_map_poll(idle);
    for (int k = 0; k < 6; ++k) {
        sense_link_op_t op;
        uint16_t regs[LINK_MAX_REGS] = { 0u };
        if (!sense_link_next(&bs.sl, g_rig.ms, idle, &op)) {
            break;
        }
        const int res = bs_exchange(&op, regs);
        sense_link_done(&bs.sl, res, op.write ? NULL : regs, g_rig.ms);
    }
    bs_alerts();
    sense_link_meter_t m;
    sense_link_meter(&bs.sl, &m);
    (void)servo_source_step(&bs.src, g_rig.ms, true, LINK_PROTOCOL_MINOR, &m);
}

/** @brief What a frame hands the screens. */
static void bs_frame(void)
{
    uint32_t at = 0u;
    const servo_source_id_t id = servo_source_id(&bs.src);
    const uint32_t changes = servo_source_changes(&bs.src);
    servo_screen_set_enc_held(sense_link_enc_on(&bs.sl));
    bs_encoder();
    servo_screen_source_why(servo_source_why(&bs.src));
    const servo_source_why_t why = servo_source_dropped(&bs.src, &at);
    servo_screen_source_dropped(why, at);
    servo_screen_source(id, changes);
    sense_link_win_t w;
    while (sense_link_take_win(&bs.sl, &w)) {
        servo_screen_window(&w, id, changes);
    }
    char text[UI_ALERT_MAX];
    const bool have = ui_alert_slot_take(&bs.slot, text, sizeof(text));
    (void)ui_alert_band_update(&bs.band, have ? text : NULL, bs.slot.taken,
                               bs.slot.withdrawn);
}

/** @brief One ms of the sensors. */
static void bs_ms(void)
{
    if (!bs.on) {
        return;
    }
    for (unsigned c = 0u; c < 3u; ++c) {    /* FAST alone is the meter */
        bs.ina->amps[c] = (double)bp_meter_a;
        bs.ina->volts[c] = ra.rail_was ? (double)ra_rail_mv() / 1000.0 : 0.0;
    }
    const float deg = (ra.sv.position_us - 1500.0f) * DEG_PER_US;
    bs.enc->raw = (uint16_t)((CENTER_COUNT
                              + (int)lroundf(deg * 4096.0f / 360.0f)) & 4095);
    sense_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    sense_page_cmd(&bs.page, &cmd);
    sense_svc_step(&bs.svc, &cmd, &bs.snap);
    sense_page_publish(&bs.page, &bs.snap, 0u);
    bs.us += 1000u;
    if (g_rig.ms % 50u == 0u) {
        bs_poll();
    }
    if (g_rig.ms % 20u == 0u) {
        bs_frame();
    }
}

/** @brief PLANE under the router: its events; the tick is the router's.
 *  @param e The event, body pixels. */
static void bs_event(const touch_event_t *e)
{
    touch_event_t t = *e;
    t.point.y = (int16_t)(t.point.y + UI_BAND_H);
    ui_router_event(&t);
}

/** @brief The bench's sensors from power-on, SERVO on OUTPUTS: PLANE's first
 *         port moves the INA3221 to CH3, the ports' 5V.  After bp_up().
 *  @param enc The AS5600 is connected; it is on in SETUP either way. */
static void bs_up(bool enc)
{
    memset(&bs, 0, sizeof(bs));
    sense_bus_t scratch;
    memset(&scratch, 0, sizeof(scratch));
    bs.ina = fake_add(&bs.bus, FAKE_INA3221, 0x40u, 0.1);
    bs.enc = fake_add(&bs.bus, FAKE_AS5600, AS5600_ADDR, 0.0);
    bs.enc->present = enc;
    bs.us = 5000000u;
    outputs_init(&bs.out, 0u);
    sense_page_init(&bs.page);
    const sense_svc_io_t io = {
        .sched = { { fake_read, fake_write, &bs.bus }, bs_now_us, bs_nothing,
                   &bs.bus },
        .open = bs_open_bus, .close = bs_nothing, .ask = bs_ask,
    };
    sense_svc_init(&bs.svc, &io);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    sense_link_init(&bs.sl);
    sense_map_link_init(&bs.ml);
    servo_source_init(&bs.src);
    bs_want();
    sense_link_came_up(&bs.sl, LINK_PROTOCOL_MINOR, g_rig.ms);
    sense_map_link_came_up(&bs.ml, LINK_PROTOCOL_MINOR, g_rig.ms);
    bs.source = -1;
    ra_mute = true;
    bs.on = true;
}

/** @brief Two servos on the table in place of the plane, on PROG PORT 1 and
 *         2.  After bp_up(). */
static void bs_table(void)
{
    static plane_t p;
    CHECK_EQ(plane_init(&p, PLANE_SERVOS), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_SERVOS, 2u), PLANE_OK);
    for (int i = 0; i < 4; ++i) {
        bp.at[i] = PLANE_K_NONE;
    }
    bp_fit(&p, PLANE_K_SERVO_1, "KST_X10-0000A", 1u, true);
    bp_fit(&p, PLANE_K_SERVO_2, "KST_X10-0000B", 2u, true);
    pcard_plane("Bixler", &p);
}

/** @brief PLANE opened as bp_open() does, then the router over it. */
static void bs_open(void)
{
    static ui_screen_t s_routed;
    bp_open();
    s_routed = *scr;
    s_routed.event = bs_event;
    s_routed.tick = ui_router_tick;
    scr = &s_routed;
}

/** @brief The sensors off. */
static void bs_down(void)
{
    scr = plane_screen();
    bp_down();
    bs.on = false;
    ra_mute = false;
}
