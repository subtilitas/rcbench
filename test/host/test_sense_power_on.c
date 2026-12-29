/**
 * @file
 * @brief The rbmod carrier's INA3221 from power-on with a programming port
 *        kept as SERVO's target: the settings' map, the panel's links, the
 *        IOmcu's pages and schedule, the part on a modelled bus, the rail's
 *        meter and LIMIT RUN's METER row.
 *
 * The failure this is about: a kept target that reaches the screens and not
 * the channel the IOmcu reads at 1kHz, so METER stays red until the target
 * is changed.  publish_sense() and the polls of panel_sense.c and
 * panel_services.c are written out here: those files need ESP-IDF.
 *
 * Cases:
 * - a_kept_port_has_its_meter_after_power_on
 * - a_kept_port_has_its_meter_after_the_link_comes_back
 * - the_start_switches_no_output_on
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>
#include <string.h>

#include "board_fix.h"
#include "fake_ina.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_version.h"
#include "outputs.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "sense_link.h"
#include "sense_map.h"
#include "sense_map_link.h"
#include "sense_page.h"
#include "sense_svc.h"
#include "servo_screen.h"
#include "servo_source.h"
#include "settings.h"
#include "settings_sensors.h"
#include "ui_board.h"
#include "servo_screen_core_int.h"
#include "servo_limit_int.h"

/** @brief The panel's poll, ms. */
#define POLL_MS 50u
/** @brief From link-up to the meter's reading at most, polls: the map's
 *         500ms rest, the part's 1s retry, the meter's 1s, and slack. */
#define READY_POLLS 80u

/** @brief One start. */
typedef struct {
    uint8_t  rev;      /**< the carrier's version, V1 or V2                 */
    int      target;   /**< SET_SERVO_TARGET as kept, 1 to 4                */
    int      kept;     /**< FAST in the IOmcu's flash; -1 none, -2 no map   */
    unsigned link;     /**< the IOmcu runs so long before the link, ms      */
    unsigned board;    /**< the poll at which the UI applies the board      */
    unsigned part;     /**< the poll at which the INA3221 answers           */
} boot_t;

/** @brief Both ends. */
static struct {
    fake_bus_t       bus;     /**< the parts on the wire                    */
    fake_part_t     *ina;     /**< the INA3221 at 0x40                      */
    uint64_t         us;      /**< the one clock                            */
    sense_svc_t      svc;     /**< the IOmcu's core 1                       */
    sense_snap_t     snap;    /**< what it read                             */
    sense_page_t     page;    /**< the IOmcu's pages                        */
    outputs_t        out;     /**< its bank                                 */
    sense_link_t     sl;      /**< the panel's end of SENSE                 */
    sense_map_link_t ml;      /**< the panel's end of SENSE_MAP             */
    servo_source_t   src;     /**< the rail's meter                         */
    sense_setup_t    want;    /**< as published                             */
    sense_map_want_t map;     /**< as published                             */
    unsigned         wins;    /**< windows handed to the screens            */
    unsigned         other;   /**< writes to a page that is not a monitor's */
} rig;

static uint64_t now_us(void *ctx)
{
    (void)ctx;
    return rig.us;
}

static uint32_t ms(void) { return (uint32_t)(rig.us / 1000u); }

static void nothing(void *ctx) { (void)ctx; }

static bool open_bus(void *ctx, uint8_t sda, uint8_t scl)
{
    (void)ctx;
    return sda != scl;
}

static sense_err_t ask(void *ctx, uint8_t addr)
{
    return fake_find(ctx, addr) != NULL ? SENSE_OK : SENSE_NACK;
}

/* publish_sense(). */
static void publish(void)
{
    settings_sensors_map_t m;
    settings_sensors_map(&m);
    rig.want = (sense_setup_t){
        .i3221 = m.one_on, .as5600 = settings_get_bool(SET_ENC_EN),
        .sda = (int8_t)settings_get_int(SET_SENSE_SDA),
        .scl = (int8_t)settings_get_int(SET_SENSE_SCL),
        .i228_addr = 0x45u, .i228_uohm = 200u, .i228_max_da = 2048u,
        .i3221_addr = m.one_addr, .i3221_dmohm = m.one_dmohm,
        .i3221_ch = m.one_ch, .i3221_parts = m.parts,
        .i3221_unwatched = m.fast == LINK_SM_FAST_NONE,
        .i3221_fast_off_ch1 = m.fast != LINK_SM_FAST_NONE && m.fast % 3u != 0u,
    };
    memset(&rig.map, 0, sizeof(rig.map));
    memcpy(rig.map.regs, m.regs, sizeof(rig.map.regs));
    rig.map.dark  = m.dark;
    rig.map.nobus = rig.want.sda < 0 || rig.want.scl < 0;
}

/* settings_changed(), for what the monitors follow. */
static void changed(setting_id_t id)
{
    if (settings_sensors_row(id) || id == SET_SERVO_TARGET
        || id == SET_ENC_EN || id == SET_SENSE_SDA || id == SET_SENSE_SCL) {
        publish();
    }
}

/* The IOmcu, @p n milliseconds. */
static void far_ms(unsigned n)
{
    while (n-- > 0u) {
        sense_cmd_t cmd;
        memset(&cmd, 0, sizeof(cmd));
        sense_page_cmd(&rig.page, &cmd);
        sense_svc_step(&rig.svc, &cmd, &rig.snap);
        sense_page_publish(&rig.page, &rig.snap, 0u);
        rig.us += 1000u;
    }
}

/* A write as the carrier's IOmcu judges it.  Returns the exchange's result. */
static int far_write(uint8_t page, uint8_t off, uint8_t n, const uint16_t *in)
{
    const outbind_roles_t *r = outbind_roles((uint16_t)OUTBIND_BOARD_RBMOD);
    uint8_t nack = LINK_NACK_BAD_VALUE;
    if (page == (uint8_t)LINK_PAGE_SENSE_MAP) {
        nack = board_fix_map_ok(r, in)
                   ? sense_map_write(&rig.page, off, n, in, &rig.out, 0u) : nack;
    } else if (page == (uint8_t)LINK_PAGE_SENSE) {
        nack = board_fix_write_ok(r, page, off, n, in)
                   ? sense_page_write(&rig.page, off, n, in, &rig.out, 0u) : nack;
    } else {
        ++rig.other;
    }
    return nack != 0u ? (int)nack : SENSE_LINK_ACK;
}

/* A read of the monitors' pages. */
static void far_read(uint8_t page, uint8_t off, uint8_t n, uint16_t *out)
{
    if (page == (uint8_t)LINK_PAGE_SENSE_MAP) {
        sense_map_read(&rig.page, off, n, out);
    } else if (page == (uint8_t)LINK_PAGE_SENSE) {
        sense_page_read(&rig.page, off, n, out);
    } else if (page == (uint8_t)LINK_PAGE_SERVO_WIN) {
        sense_win_read(&rig.page, off, n, out);
    } else if (page == (uint8_t)LINK_PAGE_SERVO_SENSE) {
        sense_servo_read(&rig.page, off, n, out);
    }
}

/* sense_map_service() and sense_link_service() on a bench at rest, then
 * what the frame hands the SERVO screens. */
static void poll(void)
{
    uint16_t regs[LINK_MAX_REGS];
    sense_map_link_want(&rig.ml, &rig.map, ms());
    sense_map_link_op_t mo;
    for (int k = 0; k < 2
         && sense_map_link_next(&rig.ml, ms(),
                                !sense_map_link_waits_for_pins(&rig.ml, &rig.sl),
                                &mo); ++k) {
        int res = SENSE_MAP_LINK_ACK;
        memset(regs, 0, sizeof(regs));
        if (mo.write) {
            res = far_write(mo.page, mo.off, mo.n, mo.regs);
        } else {
            far_read(mo.page, mo.off, mo.n, regs);
        }
        sense_map_link_done(&rig.ml, res, mo.write ? NULL : regs, ms());
    }
    sense_link_set_map(&rig.sl, sense_map_link_page(&rig.ml));
    sense_link_set_map_held(&rig.sl, sense_map_link_held(&rig.ml));
    if (sense_map_link_take_reread(&rig.ml)) {
        sense_link_reread(&rig.sl);
    }
    sense_link_want(&rig.sl, &rig.want, ms());
    sense_link_op_t so;
    for (int k = 0; k < 6 && sense_link_next(&rig.sl, ms(), true, &so); ++k) {
        int res = SENSE_LINK_ACK;
        memset(regs, 0, sizeof(regs));
        if (so.write) {
            res = far_write(so.page, so.off, so.n, so.regs);
        } else {
            far_read(so.page, so.off, so.n, regs);
        }
        sense_link_done(&rig.sl, res, so.write ? NULL : regs, ms());
    }
    sense_link_meter_t m;
    sense_link_meter(&rig.sl, &m);
    const servo_source_id_t id =
        servo_source_step(&rig.src, ms(), true, LINK_PROTOCOL_MINOR, &m);
    const uint32_t changes = servo_source_changes(&rig.src);
    servo_screen_clock(ms());
    servo_screen_set_link(true);
    servo_screen_source_why(servo_source_why(&rig.src));
    servo_screen_source(id, changes);
    sense_link_win_t w;
    while (sense_link_take_win(&rig.sl, &w)) {
        servo_screen_window(&w, id, changes);
        ++rig.wins;
    }
}

/* The link comes up: link_came_up() for the monitors. */
static void link_up(void)
{
    sense_link_want(&rig.sl, &rig.want, ms());
    sense_link_came_up(&rig.sl, LINK_PROTOCOL_MINOR, ms());
    sense_map_link_want(&rig.ml, &rig.map, ms());
    sense_map_link_came_up(&rig.ml, LINK_PROTOCOL_MINOR, ms());
    sense_link_set_map(&rig.sl, sense_map_link_page(&rig.ml));
    sense_link_set_map_held(&rig.sl, false);
}

/* The link goes: the edge of poll_far_end(). */
static void link_down(void)
{
    sense_link_lost(&rig.sl);
    sense_map_link_lost(&rig.ml);
    sense_link_set_map(&rig.sl, false);
    sense_link_set_map_held(&rig.sl, false);
    (void)servo_source_step(&rig.src, ms(), false, 0u, NULL);
    servo_screen_set_link(false);
}

/* The IOmcu starts on what its flash holds. */
static void far_boot(const boot_t *t)
{
    const outbind_roles_t *r = outbind_roles((uint16_t)OUTBIND_BOARD_RBMOD);
    sense_bus_t scratch;
    memset(&scratch, 0, sizeof(scratch));
    fake_bus_init(&rig.bus, &scratch);
    rig.ina = fake_add(&rig.bus, FAKE_INA3221, 0x40u, 0.1);
    rig.ina->present = t->part == 0u;
    rig.us = 3000000u;
    outputs_init(&rig.out, 0u);
    const sense_svc_io_t io = {
        .sched = { { fake_read, fake_write, &rig.bus }, now_us, nothing,
                   &rig.bus },
        .open = open_bus, .close = nothing, .ask = ask,
    };
    sense_svc_init(&rig.svc, &io);
    sense_page_init(&rig.page);
    uint16_t cfg[LINK_SN_CONFIG_COUNT];
    sense_page_defaults(cfg);
    cfg[LINK_SN_SDA_PIN] = r->sda;
    cfg[LINK_SN_SCL_PIN] = r->scl;
    CHECK_EQ(sense_page_write(&rig.page, 0u, (uint8_t)LINK_SN_CONFIG_COUNT, cfg,
                              &rig.out, 0u), 0u);
    if (t->kept == -2) {
        return;
    }
    uint16_t map[LINK_SM_KEPT] = { 0u };
    map[LINK_SM_ENABLE] = 1u;
    map[LINK_SM_FAST] = t->kept < 0 ? (uint16_t)LINK_SM_FAST_NONE
                                    : (uint16_t)t->kept;
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        map[LINK_SM_SHUNT(c)] = 1000u;
    }
    for (unsigned c = 0u; c < 3u; ++c) {
        map[LINK_SM_WATCH(c)] = r->ina.watch[c];
    }
    CHECK_EQ(sense_map_restore(&rig.page, map, 1u, &rig.out, 0u), 0u);
}

/* Both boards from power-on to READY_POLLS after the last thing to come. */
static void start(const boot_t *t)
{
    memset(&rig, 0, sizeof(rig));
    /* The panel's load: the target, and no key of the carrier's rows. */
    ui_board_set((uint16_t)OUTBIND_BOARD_PICO_HEADER);
    (void)ui_board_apply_pins(NULL);
    settings_set_store(NULL);
    settings_init();
    settings_set(SET_RBMOD_REV, (float)t->rev);
    settings_set(SET_RBMOD_PORTS, 2.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    settings_set(SET_SERVO_TARGET, (float)t->target);
    outbind_rbmod_rev_set(t->rev);
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    svs_reset();
    servo_screen_set_link(false);
    far_boot(t);
    sense_link_init(&rig.sl);
    sense_map_link_init(&rig.ml);
    servo_source_init(&rig.src);
    publish();
    far_ms(t->link);
    link_up();
    const unsigned last = t->board > t->part ? t->board : t->part;
    for (unsigned k = 0u; k <= last + READY_POLLS; ++k) {
        if (k == t->board) {
            ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
            (void)ui_board_rev_step(t->rev, changed);
            (void)ui_board_apply_pins(changed);
        }
        if (k == t->part) {
            rig.ina->present = true;
        }
        poll();
        far_ms(POLL_MS);
    }
}

/* The INA3221's CH3 is the meter, its windows arrive and METER is met. */
static bool metered(void)
{
    const unsigned was = rig.wins;
    for (unsigned k = 0u; k < 20u; ++k) {
        poll();
        far_ms(POLL_MS);
    }
    return servo_source_id(&rig.src) == SERVO_SOURCE_INA3221
           && rig.page.map[LINK_SM_FAST] == 2u && rig.wins - was >= 18u
           && lim_meter_why() == NULL;
}

/** @brief The starts: each version and port, each FAST the flash can hold,
 *         the link, the board and the part early and late. */
#define STARTS (2u * 4u * 5u * 3u * 2u * 2u)

/* Start @p i of STARTS. */
static boot_t start_no(unsigned i)
{
    static const unsigned k_link[2] = { 0u, 730u };
    static const unsigned k_poll[3] = { 0u, 7u, 40u };
    boot_t t;
    t.rev    = (i % 2u == 0u) ? OUTBIND_RBMOD_V1 : OUTBIND_RBMOD_V2;
    i /= 2u;
    t.target = 1 + (int)(i % 4u);
    i /= 4u;
    t.kept   = (int)(i % 5u) - 2;
    i /= 5u;
    t.board  = k_poll[i % 3u];
    i /= 3u;
    t.link   = k_link[i % 2u];
    t.part   = k_poll[2u * (i / 2u)];
    return t;
}

TEST_CASE(a_kept_port_has_its_meter_after_power_on)
{
    for (unsigned i = 0u; i < STARTS; ++i) {
        const boot_t t = start_no(i);
        start(&t);
        if (!metered()) {
            T_FAIL("V%u J1-%d, flash FAST %d, link %ums, board %u, part %u: "
                   "why %d, FAST %u, %s", (unsigned)t.rev, t.target, t.kept,
                   t.link, t.board, t.part, (int)servo_source_why(&rig.src),
                   (unsigned)rig.page.map[LINK_SM_FAST],
                   lim_meter_why() != NULL ? lim_meter_why() : "met");
        }
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), t.target);
    }
}

TEST_CASE(a_kept_port_has_its_meter_after_the_link_comes_back)
{
    const boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 730u, 7u, 0u };
    for (unsigned gap = 0u; gap <= 3000u; gap += 500u) {
        start(&t);
        link_down();
        CHECK(lim_meter_why() != NULL);
        far_ms(gap);
        link_up();
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            poll();
            far_ms(POLL_MS);
        }
        CHECK(metered());
    }
}

/* The start writes the monitors' pages alone; the ports' 5V and the pulse,
 * with PORT PWM kept ON, stay off. */
TEST_CASE(the_start_switches_no_output_on)
{
    for (unsigned i = 0u; i < STARTS; ++i) {
        const boot_t t = start_no(i);
        if (t.kept != 2) {
            continue;
        }
        start(&t);
        CHECK(metered());
        CHECK_EQ(rig.other, 0u);
        CHECK(!outputs_driving(&rig.out));
        CHECK(!prog5v_box_on());
        CHECK(prog_choice_needs_5v());
        CHECK(!prog_choice_want_pwm());
    }
}

int main(void)
{
    RUN(a_kept_port_has_its_meter_after_power_on);
    RUN(a_kept_port_has_its_meter_after_the_link_comes_back);
    RUN(the_start_switches_no_output_on);
    return test_summary("sense_power_on");
}
