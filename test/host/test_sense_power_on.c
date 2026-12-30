/**
 * @file
 * @brief The rbmod carrier's INA3221 from the panel's start with a
 *        programming port kept as SERVO's target: the settings' map, the
 *        panel's passes (sense_pass.h) over the link's frames, the IOmcu's
 *        pages and schedule, the part on a modelled bus, the rail's meter and
 *        LIMIT RUN's METER row.
 *
 * The panel's own rows for the soldered INA3221 hold what a panel without a
 * carrier had there until the UI applies the board, some polls after the link
 * came up: they are not written before that (sense_gate.h).  The link
 * cuts a write into frames of 4 registers, and the IOmcu judges each one.
 * publish_sense() and the order of the poll are written out here: those files
 * need ESP-IDF.
 *
 * Cases:
 * - a_panel_restart_keeps_the_meter_of_a_running_iomcu
 * - a_panel_restart_writes_nothing
 * - another_board_is_written_from_its_own_rows
 * - a_link_lost_before_the_board_is_applied_blocks_nothing
 * - nothing_is_written_while_the_servo_outputs_are_not_known
 * - a_board_without_a_servo_output_is_written
 * - a_lost_answer_is_settled_by_the_page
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
#include "link_can.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_port.h"
#include "link_version.h"
#include "outputs.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "sense_gate.h"
#include "sense_link.h"
#include "sense_map.h"
#include "sense_map_link.h"
#include "sense_page.h"
#include "sense_pass.h"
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

/** @brief What the panel's store holds in the soldered INA3221's rows, as a
 *         panel had them before a carrier answered. */
typedef enum {
    ROWS_NEW = 0,   /**< the part not fitted                                */
    ROWS_OUT,       /**< fitted, CH1 on OUT 1                               */
    ROWS_PORT,      /**< fitted, CH1 on the target's port                   */
    ROWS_COUNT
} rows_t;

/** @brief One start. */
typedef struct {
    uint8_t  rev;      /**< the carrier's version, V1 or V2                 */
    int      target;   /**< SET_SERVO_TARGET as kept, 1 to 4                */
    int      kept;     /**< FAST in the IOmcu's flash; -1 none, -2 no record*/
    unsigned link;     /**< the IOmcu runs so long before the link, ms      */
    unsigned board;    /**< the poll at which the UI applies the board      */
    unsigned part;     /**< the poll at which the INA3221 answers           */
    rows_t   rows;     /**< the soldered part's rows in the panel's store   */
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
    link_dev_t       dev;     /**< its end of the link                      */
    link_host_t      host;    /**< the panel's end                          */
    sense_link_t     sl;      /**< the panel's end of SENSE                 */
    sense_map_link_t ml;      /**< the panel's end of SENSE_MAP             */
    servo_source_t   src;     /**< the rail's meter                         */
    sense_setup_t    want;    /**< as published                             */
    sense_map_want_t map;     /**< as published                             */
    unsigned         wins;    /**< windows handed to the screens            */
    unsigned         other;   /**< writes to a page that is not a monitor's */
    sense_gate_t     gate;    /**< the board applied, by link-up            */
    uint64_t         pins;    /**< the servo outputs' pins, as recorded     */
    uint16_t         board;   /**< the board the IOmcu runs on              */
    unsigned         writes;  /**< write frames to SENSE and SENSE_MAP      */
    unsigned         saves;   /**< of them, those that moved a register: a
                                   save to the IOmcu's flash                */
    uint32_t         told;    /**< the two halves' events, all of them      */
    uint8_t          deaf;    /**< a page whose next write is taken and its
                                   answer lost, 0 none                      */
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

/* IDENTITY: the capability word is all that is read of it. */
static void rd_id(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    memset(out, 0, n * sizeof(out[0]));
}

static void rd_sense(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_page_read(&rig.page, off, n, out);
}

/* The IOmcu's write of the SENSE page (iomcu_sense.c). */
static uint8_t wr_sense(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    ++rig.writes;
    if (!board_fix_write_ok(outbind_roles(rig.board),
                            (uint8_t)LINK_PAGE_SENSE, off, n, in)) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    uint16_t was[LINK_SN_CONFIG_COUNT];
    memcpy(was, rig.page.sense, sizeof(was));
    const uint8_t nack = sense_page_write(&rig.page, off, n, in, &rig.out, 0u);
    rig.saves += memcmp(was, rig.page.sense, sizeof(was)) != 0 ? 1u : 0u;
    return nack;
}

static void rd_servo(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_servo_read(&rig.page, off, n, out);
}

static void rd_win(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_win_read(&rig.page, off, n, out);
}

static void rd_map(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_map_read(&rig.page, off, n, out);
}

/* sense_map_wr() of the IOmcu: the board's own INA3221 judged on the map as
 * the write would leave it. */
static uint8_t wr_map(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    ++rig.writes;
    if ((unsigned)off + n <= (unsigned)LINK_SM_KEPT) {
        uint16_t next[LINK_SM_KEPT];
        sense_map_read(&rig.page, 0u, (uint8_t)LINK_SM_KEPT, next);
        memcpy(&next[off], in, n * sizeof(in[0]));
        if (!board_fix_map_ok(outbind_roles(rig.board), next)) {
            return (uint8_t)LINK_NACK_BAD_VALUE;
        }
    }
    uint16_t was[LINK_SM_KEPT];
    memcpy(was, rig.page.map, sizeof(was));
    const uint8_t nack = sense_map_write(&rig.page, off, n, in, &rig.out, 0u);
    rig.saves += memcmp(was, rig.page.map, sizeof(was)) != 0 ? 1u : 0u;
    return nack;
}

/** @brief The IOmcu's pages the monitors read.  A write to any other page is
 *         refused, and counted by carry(). */
static const link_page_t k_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, rd_id, NULL },
    { LINK_PAGE_SENSE, LINK_SN_COUNT, rd_sense, wr_sense },
    { LINK_PAGE_SERVO_SENSE, LINK_SS_COUNT, rd_servo, NULL },
    { LINK_PAGE_SERVO_WIN, LINK_SW_COUNT, rd_win, NULL },
    { LINK_PAGE_SENSE_MAP, LINK_SM_COUNT, rd_map, wr_map },
};

/* One exchange over the frames of the bus, as the panel's exchange(). */
static bool carry(void *ctx, link_host_t *h, const link_msg_t *req,
                  link_msg_t *reply)
{
    (void)ctx;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    link_msg_t in, ans, part;
    CHECK_EQ(link_can_encode(req, f, LINK_CAN_MAX_FRAMES), 1u);
    CHECK(link_can_decode(&f[0], &in));
    if (in.op == LINK_OP_WRITE && in.page != (uint8_t)LINK_PAGE_SENSE
        && in.page != (uint8_t)LINK_PAGE_SENSE_MAP) {
        ++rig.other;
    }
    CHECK(link_dev_dispatch(&rig.dev, &in, &ans, ms()));
    if (in.op == LINK_OP_WRITE && in.page == rig.deaf) {
        rig.deaf = 0u;
        link_host_abandon(h);
        return false;
    }
    const size_t n = link_can_encode(&ans, f, LINK_CAN_MAX_FRAMES);
    for (size_t i = 0u; i < n; ++i) {
        if (link_can_decode(&f[i], &part)
            && link_host_accept(h, &part, ms(), reply)) {
            return true;
        }
    }
    link_host_abandon(h);
    return false;
}

static uint32_t port_ms(void *ctx)
{
    (void)ctx;
    return ms();
}

static const link_port_t k_port = { carry, port_ms, NULL, NULL };

/* sense_map_service() and sense_link_service() on a bench at rest, then
 * what the frame hands the SERVO screens. */
static void poll(void)
{
    const bool ours = sense_gate_open(&rig.gate);
    sense_map_pass(&rig.ml, &rig.sl, ours ? &rig.map : NULL,
                   ours ? &rig.want : NULL, true, &rig.host, &k_port);
    sense_link_pass(&rig.sl, ours ? &rig.want : NULL, true, &rig.host, &k_port);
    rig.told |= sense_map_link_event(&rig.ml, ms(), NULL, NULL)
                | sense_link_event(&rig.sl, ms());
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
    link_host_init(&rig.host, ms());
    rig.host.held_reads = true;
    rig.host.numbered = true;
    if (rig.sl.want_set) {
        sense_link_want(&rig.sl, &rig.want, ms());
    }
    sense_link_came_up(&rig.sl, LINK_PROTOCOL_MINOR, ms());
    if (rig.ml.want_set) {
        sense_map_link_want(&rig.ml, &rig.map, ms());
    }
    sense_map_link_came_up(&rig.ml, LINK_PROTOCOL_MINOR, ms());
    sense_link_set_map(&rig.sl, sense_map_link_page(&rig.ml));
    sense_link_set_map_held(&rig.sl, false);
    sense_gate_close(&rig.gate);
}

/* read_outputs_binding(): the servo outputs' pins, or pages that did not
 * read. */
static void outputs_read(uint64_t pins, bool known)
{
    rig.pins = known ? pins : 0u;
    sense_gate_pins(&rig.gate, known);
}

/* One frame of the UI, for what the monitors follow. */
static void frame(void)
{
    const unsigned up = sense_gate_frame_begin(&rig.gate);
    ui_board_set(rig.board);
    (void)ui_board_rev_step(rig.board == (uint16_t)OUTBIND_BOARD_RBMOD
                                ? outbind_rbmod_rev() : 0u, changed);
    if (settings_sensors_set_tester_rail(ui_board_tester_rail(rig.pins))) {
        publish();
    }
    (void)ui_board_apply_pins(changed);
    sense_gate_frame_end(&rig.gate, up);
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
    link_dev_init(&rig.dev, k_pages,
                  (uint8_t)(sizeof(k_pages) / sizeof(k_pages[0])), NULL, ms());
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
    cfg[LINK_SN_ENABLE] = LINK_SN_EN_AS5600;
    CHECK_EQ(sense_page_write(&rig.page, 0u, (uint8_t)LINK_SN_CONFIG_COUNT, cfg,
                              &rig.out, 0u), 0u);
    if (t->kept == -2) {
        /* No record in flash: the board's own map. */
        static out_store_t none;
        memset(&none, 0, sizeof(none));
        board_fix_store(r, &none);
        CHECK_EQ(sense_map_restore(&rig.page, none.sense_map,
                                   none.sense_map_set, &rig.out, 0u), 0u);
        return;
    }
    uint16_t map[LINK_SM_KEPT] = { 0u };
    map[LINK_SM_ENABLE] = 1u;
    map[LINK_SM_FAST] = t->kept < 0 ? (uint16_t)LINK_SM_FAST_NONE
                                    : (uint16_t)t->kept;
    for (unsigned c = 0u; c < LINK_SM_CHANNELS; ++c) {
        map[LINK_SM_SHUNT(c)] = 1000u;
    }
    map[LINK_SM_SHUNT(0)] = 444u;       /* as the panel's rows have it */
    for (unsigned c = 0u; c < 3u; ++c) {
        map[LINK_SM_WATCH(c)] = r->ina.watch[c];
    }
    CHECK_EQ(sense_map_restore(&rig.page, map, 1u, &rig.out, 0u), 0u);
}

/* The soldered part's rows as the panel's store holds them. */
static void store_rows(const boot_t *t)
{
    settings_set(SET_INA_FIT(0), t->rows != ROWS_NEW ? 1.0f : 0.0f);
    settings_set(SET_INA_W(0), t->rows == ROWS_PORT
                                   ? (float)(SENS_W_PORT_1 + t->target - 1)
                                   : (float)SENS_W_OUT_1);
    /* 44.4mOhm on CH1 beside 100.0mOhm on CH2 and CH3. */
    settings_set(SET_INA_SH(0), 44.4f);
    settings_set(SET_ENC_EN, 1.0f);     /* and no AS5600 on the bus */
}

/* The panel alone, from its reset: the IOmcu runs on. */
static void panel_start(const boot_t *t)
{
    memset(&rig.sl, 0, sizeof(rig.sl));
    memset(&rig.ml, 0, sizeof(rig.ml));
    memset(&rig.src, 0, sizeof(rig.src));
    /* The panel's load: the target, and no key of the carrier's rows. */
    ui_board_set((uint16_t)OUTBIND_BOARD_PICO_HEADER);
    (void)ui_board_apply_pins(NULL);
    settings_set_store(NULL);
    settings_init();
    settings_set(SET_RBMOD_REV, (float)t->rev);
    settings_set(SET_RBMOD_PORTS, 2.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    settings_set(SET_SERVO_TARGET, (float)t->target);
    store_rows(t);
    outbind_rbmod_rev_set(t->rev);
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    svs_reset();
    servo_screen_set_link(false);
    sense_link_init(&rig.sl);
    sense_map_link_init(&rig.ml);
    servo_source_init(&rig.src);
    publish();
    far_ms(t->link);
    link_up();
    const unsigned last = t->board > t->part ? t->board : t->part;
    for (unsigned k = 0u; k <= last + READY_POLLS; ++k) {
        if (k == t->board) {
            frame();
        }
        if (k == t->part) {
            rig.ina->present = true;
        }
        poll();
        far_ms(POLL_MS);
    }
}

/* Both boards from power-on to READY_POLLS after the last thing to come. */
static void start(const boot_t *t)
{
    memset(&rig, 0, sizeof(rig));
    rig.board = (uint16_t)OUTBIND_BOARD_RBMOD;
    far_boot(t);
    panel_start(t);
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
#define STARTS (2u * 4u * 5u * 3u * 2u * 2u * (unsigned)ROWS_COUNT)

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
    i /= 2u;
    t.part   = k_poll[2u * (i % 2u)];
    t.rows   = (rows_t)(i / 2u);
    return t;
}

/* A start's meter, with the start named when it is not there. */
static void check_metered(const boot_t *t)
{
    if (!metered()) {
        T_FAIL("V%u J1-%d, rows %d, flash FAST %d, link %ums, board %u, part "
               "%u: why %d, FAST %u, %s", (unsigned)t->rev, t->target,
               (int)t->rows, t->kept, t->link, t->board, t->part,
               (int)servo_source_why(&rig.src),
               (unsigned)rig.page.map[LINK_SM_FAST],
               lim_meter_why() != NULL ? lim_meter_why() : "met");
    }
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), t->target);
}

/* The IOmcu's map was good, the panel alone starts again: each poll at which
 * the UI can apply the board, from the first on. */
TEST_CASE(a_panel_restart_keeps_the_meter_of_a_running_iomcu)
{
    for (unsigned rows = 0u; rows < (unsigned)ROWS_COUNT; ++rows) {
        for (unsigned board = 0u; board < 30u; ++board) {
            boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 0u, 0u, 0u, ROWS_NEW };
            start(&t);
            check_metered(&t);
            t.rows  = (rows_t)rows;
            t.board = board;
            panel_start(&t);
            check_metered(&t);
        }
    }
}

/* The same restarts: the rows the panel's store had before a carrier, or
 * the carrier's own, reach no register, no flash and no alert, however late
 * the UI's frame is. */
TEST_CASE(a_panel_restart_writes_nothing)
{
    for (unsigned rows = 0u; rows < (unsigned)ROWS_COUNT; ++rows) {
        for (unsigned board = 0u; board < 30u; ++board) {
            boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 0u, 0u, 0u, ROWS_NEW };
            start(&t);
            check_metered(&t);
            t.rows  = (rows_t)rows;
            t.board = board;
            rig.writes = rig.saves = 0u;
            rig.told = 0u;
            panel_start(&t);
            check_metered(&t);
            CHECK_EQ(rig.writes, 0u);
            CHECK_EQ(rig.saves, 0u);
            /* The encoder's row is on and none is on the bus: said. */
            CHECK_EQ(rig.told & ~(uint32_t)SENSE_LINK_EV_ENC_SILENT, 0u);
        }
    }
}

/* The IOmcu gone, one on another board in its place, or on one this panel
 * does not know: nothing of the board before is written to it, and the
 * settings' own rows are once a frame has passed. */
TEST_CASE(another_board_is_written_from_its_own_rows)
{
    static const uint16_t k_board[3] = {
        (uint16_t)OUTBIND_BOARD_PICO_HEADER, (uint16_t)OUTBIND_BOARD_UNKNOWN,
        0x7F31u,
    };
    for (unsigned b = 0u; b < 3u; ++b) {
        const boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 0u, 0u, 0u, ROWS_OUT };
        start(&t);
        check_metered(&t);
        link_down();
        rig.board = k_board[b];
        rig.writes = 0u;
        link_up();
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            poll();
            far_ms(POLL_MS);
        }
        CHECK_EQ(rig.writes, 0u);
        CHECK(rig.sl.known && rig.ml.known);    /* and read */
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            frame();
            poll();
            far_ms(POLL_MS);
        }
        CHECK(rig.writes > 0u);
        CHECK_EQ(rig.page.map[LINK_SM_WATCH(0)], (uint16_t)LINK_SM_WATCH_OUT(0));
        CHECK_EQ(memcmp(rig.page.map, rig.map.regs, sizeof(rig.map.regs)), 0);
        /* And the carrier again. */
        link_down();
        rig.board = (uint16_t)OUTBIND_BOARD_RBMOD;
        far_boot(&t);
        rig.writes = 0u;
        link_up();
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            poll();
            far_ms(POLL_MS);
        }
        CHECK_EQ(rig.writes, 0u);
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            frame();
            poll();
            far_ms(POLL_MS);
        }
        check_metered(&t);
        CHECK_EQ(rig.writes, 0u);
    }
}

/* A link lost before the frame, and a frame that began before the link-up:
 * neither opens the gate for this link-up, and the next frame does. */
TEST_CASE(a_link_lost_before_the_board_is_applied_blocks_nothing)
{
    const boot_t t = { OUTBIND_RBMOD_V1, 1, -1, 0u, 0u, 0u, ROWS_PORT };
    start(&t);
    check_metered(&t);
    far_boot(&t);                   /* FAST none in its flash: a write owed */
    link_down();
    link_up();
    link_down();
    const unsigned early = sense_gate_frame_begin(&rig.gate);
    link_up();
    sense_gate_frame_end(&rig.gate, early);
    rig.writes = 0u;
    poll();
    CHECK(!sense_gate_open(&rig.gate));
    CHECK_EQ(rig.writes, 0u);
    for (unsigned k = 0u; k < READY_POLLS; ++k) {
        frame();
        poll();
        far_ms(POLL_MS);
    }
    CHECK(rig.writes > 0u);
    check_metered(&t);
}

/* The servo outputs are the 1kHz channel's, @p pins their GPIOs: a start on
 * the carrier with OUTPUTS as SERVO's target, until the map stands. */
static void start_on_outputs(uint64_t pins)
{
    const boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 0u, 0u, 0u, ROWS_PORT };
    start(&t);
    settings_set(SET_SERVO_TARGET, 0.0f);
    publish();
    outputs_read(pins, true);
    for (unsigned k = 0u; k < READY_POLLS; ++k) {
        frame();
        poll();
        far_ms(POLL_MS);
    }
    CHECK_EQ(rig.page.map[LINK_SM_FAST], rig.map.regs[LINK_SM_FAST]);
}

/* The output pages do not read at a link-up, and do 60 polls later: no
 * channel, for the pins nobody knows, is not written in between, and the
 * channel the flash holds stays. */
TEST_CASE(nothing_is_written_while_the_servo_outputs_are_not_known)
{
    const uint64_t pin = (uint64_t)1u << 1;     /* GPIO 1: rail A */
    start_on_outputs(pin);
    const uint16_t fast = rig.page.map[LINK_SM_FAST];
    CHECK(fast != (uint16_t)LINK_SM_FAST_NONE);
    link_down();
    link_up();
    outputs_read(0u, false);
    rig.writes = rig.saves = 0u;
    for (unsigned k = 0u; k < 60u; ++k) {
        frame();
        CHECK(!sense_gate_open(&rig.gate));
        poll();
        far_ms(POLL_MS);
    }
    CHECK(rig.sl.known && rig.ml.known);        /* read all the same */
    /* Read now, in the middle of a frame that began without the pins. */
    const unsigned early = sense_gate_frame_begin(&rig.gate);
    outputs_read(pin, true);
    sense_gate_frame_end(&rig.gate, early);
    CHECK(!sense_gate_open(&rig.gate));
    for (unsigned k = 0u; k < READY_POLLS; ++k) {
        frame();
        CHECK(sense_gate_open(&rig.gate));
        poll();
        far_ms(POLL_MS);
    }
    CHECK_EQ(rig.saves, 0u);
    CHECK_EQ(rig.writes, 0u);
    CHECK_EQ(rig.page.map[LINK_SM_FAST], fast);
}

/* The pages read and no output is a servo: that is known, and no channel at
 * 1kHz is written. */
TEST_CASE(a_board_without_a_servo_output_is_written)
{
    start_on_outputs((uint64_t)1u << 1);
    link_down();
    link_up();
    outputs_read(0u, false);
    outputs_read(0u, true);
    for (unsigned k = 0u; k < READY_POLLS; ++k) {
        frame();
        CHECK(sense_gate_open(&rig.gate));
        poll();
        far_ms(POLL_MS);
    }
    CHECK_EQ(rig.page.map[LINK_SM_FAST], (uint16_t)LINK_SM_FAST_NONE);
}

/* A write the IOmcu took and whose answer was lost, and the settings back at
 * what the panel had last known held: the page is read, and written back. */
TEST_CASE(a_lost_answer_is_settled_by_the_page)
{
    for (unsigned sense = 0u; sense < 2u; ++sense) {
        const boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 0u, 0u, 0u, ROWS_OUT };
        start(&t);
        check_metered(&t);
        const setting_id_t id = sense != 0u ? SET_ENC_EN : SET_INA_SH(0);
        const float was = settings_get(id);
        settings_set(id, sense != 0u ? 0.0f : 50.0f);
        publish();
        rig.deaf = (uint8_t)(sense != 0u ? LINK_PAGE_SENSE
                                         : LINK_PAGE_SENSE_MAP);
        for (unsigned k = 0u; k < READY_POLLS && rig.deaf != 0u; ++k) {
            poll();
            far_ms(POLL_MS);
        }
        CHECK_EQ(rig.deaf, 0u);
        settings_set(id, was);
        publish();
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            poll();
            far_ms(POLL_MS);
        }
        CHECK_EQ(memcmp(rig.page.map, rig.map.regs, sizeof(rig.map.regs)), 0);
        CHECK((rig.page.sense[LINK_SN_ENABLE] & LINK_SN_EN_AS5600) != 0u);
        check_metered(&t);
    }
}

TEST_CASE(a_kept_port_has_its_meter_after_power_on)
{
    for (unsigned i = 0u; i < STARTS; ++i) {
        const boot_t t = start_no(i);
        start(&t);
        check_metered(&t);
    }
}

TEST_CASE(a_kept_port_has_its_meter_after_the_link_comes_back)
{
    const boot_t t = { OUTBIND_RBMOD_V1, 1, 2, 730u, 7u, 0u,
                       ROWS_OUT };
    for (unsigned gap = 0u; gap <= 3000u; gap += 500u) {
        start(&t);
        link_down();
        CHECK(lim_meter_why() != NULL);
        far_ms(gap);
        link_up();
        for (unsigned k = 0u; k < READY_POLLS; ++k) {
            frame();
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
    RUN(a_panel_restart_keeps_the_meter_of_a_running_iomcu);
    RUN(a_panel_restart_writes_nothing);
    RUN(another_board_is_written_from_its_own_rows);
    RUN(a_link_lost_before_the_board_is_applied_blocks_nothing);
    RUN(nothing_is_written_while_the_servo_outputs_are_not_known);
    RUN(a_board_without_a_servo_output_is_written);
    RUN(a_lost_answer_is_settled_by_the_page);
    RUN(a_kept_port_has_its_meter_after_power_on);
    RUN(a_kept_port_has_its_meter_after_the_link_comes_back);
    RUN(the_start_switches_no_output_on);
    return test_summary("sense_power_on");
}
