/**
 * @file
 * @brief The rbmod carrier's version on the IOmcu's pins: iomcu_board.c, the
 *         PROG page (shared/outputs/prog_port.c) and the output layer
 *         (outputs_hw.c, out_render.c) as the firmware builds them, over pin
 *         drivers that keep every pin's pulses apart.
 *
 * prog_write() here makes the calls of iomcu_pages.c's.
 *
 *
 * Under test: with V1 set, PROG PORT 1 chosen on the panel puts a pulse on
 * GPIO 15 and on no other pin, and on V2 on GPIO 0; the row J1-n of the
 * panel's list pulses the nth plug from the left and no other pin; a KST and
 * a HITEC session on it take GPIO 15; a change to V1 and back keeps each port's slew and
 * endpoints and each watch on its GPIO, sets every FUNC to NONE and is saved;
 * V1 comes back from the kept record; the page refuses with BUSY while the
 * bank is ARMED or asked to arm, a session or the receiver line holds a port,
 * a supply is asked on or an update runs, and changes nothing then; pins the
 * silicon refuses leave the version and drive nothing; on V1 a
 * PWM output on J2-1 refuses PROG PORT 2, on V2 PROG PORT 1.
 *
 * SPDX-License-Identifier: MIT
 */
#define IOMCU_BOARD_RBMOD 1

#include "outputs_screen_rig.h"

#include "board_fix.h"
#include "board_rev_link.h"
#include "dshot.h"
#include "hitec_port.h"
#include "kst_port.h"
#include "link_crc.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_board.h"
#include "link_pages_control.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "link_pages_bustel.h"
#include "link_pages_rx.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "out_dshot.h"
#include "out_ppm.h"
#include "out_pwm.h"
#include "outputs_hw.h"
#include "outputs_pages.h"
#include "pico/stdlib.h"
#include "port_name.h"
#include "port_order.h"
#include "port_park.h"
#include "port_view.h"
#include "ports_view.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_port.h"
#include "prog_supply.h"
#include "rbmod_order.h"
#include "bustel_port.h"
#include "rx_port.h"
#include "sense_map.h"
#include "sense_page.h"
#include "settings.h"
#include "supply_page.h"
#include "ui_board.h"
#include "wire_set.h"
#include "../../shared/ui/outputs/port_view_test.h"
#include "../../shared/ui/supply/prog_choice_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* --------------------------------------------------------- the pins */

uint64_t pico_stub_us;

static unsigned g_pulses[48];   /* pulses other than 0 written, by pin */
static bool     g_bound[48];    /* the PWM generator has the pin       */
static bool     g_parked[48];   /* the pin is parked                   */

bool out_dshot_bind(uint8_t pin, uint16_t rate_kbit, bool bidirectional)
{
    (void)pin;
    (void)rate_kbit;
    (void)bidirectional;
    return true;
}
void out_dshot_release(uint8_t pin) { (void)pin; }
void out_dshot_send(uint8_t pin, uint16_t value, bool telemetry)
{
    (void)value;
    (void)telemetry;
    ++g_pulses[pin];
}
void out_dshot_stop(uint8_t pin) { (void)pin; }
bool out_dshot_wake(uint8_t pin)
{
    (void)pin;
    return false;
}
bool out_dshot_poll(uint8_t pin, bool edt, dshot_telem_t *out)
{
    (void)pin;
    (void)edt;
    (void)out;
    return false;
}
bool out_ppm_bind(uint8_t pin, uint8_t channels, uint16_t rate_hz)
{
    (void)pin;
    (void)channels;
    (void)rate_hz;
    return true;
}
void out_ppm_release(uint8_t pin) { (void)pin; }
bool out_ppm_write(uint8_t pin, const uint16_t *channel_us, uint8_t channels)
{
    (void)pin;
    (void)channel_us;
    (void)channels;
    return true;
}
void out_ppm_stop(uint8_t pin) { (void)pin; }
bool out_pwm_bind(uint8_t pin, uint16_t rate_hz)
{
    (void)rate_hz;
    CHECK(!g_parked[pin]);
    g_bound[pin] = true;
    return true;
}
void out_pwm_release(uint8_t pin) { g_bound[pin] = false; }
void out_pwm_write(uint8_t pin, uint16_t pulse_us)
{
    CHECK(g_bound[pin]);
    g_pulses[pin] += (pulse_us != 0u) ? 1u : 0u;
}
bool out_pwm_write_stamped(uint8_t pin, uint16_t pulse_us, uint64_t *frame_us)
{
    *frame_us = pico_stub_us;
    out_pwm_write(pin, pulse_us);
    return true;
}
bool port_park(uint8_t pin)
{
    CHECK(!g_parked[pin]);          /* two ports never have one pin */
    g_parked[pin] = true;
    return true;
}
void port_unpark(uint8_t pin) { g_parked[pin] = false; }

/* ------------------------------------------------- the IOmcu around it */

#define IOMCU_H

typedef struct {
    uint16_t control[LINK_CT_COUNT];
} iomcu_state_t;

static iomcu_state_t s_state;
static outputs_t     s_outputs;
static prog_port_t   s_prog;
static sense_page_t  s_sense;
static supply_page_t s_supply;
static prog_supply_t s_psup;
static rx_port_t     s_rx_port;
static bustel_port_t s_bustel;
static kst_port_t    s_kst;
static hitec_port_t  s_hitec;
static bool          g_update;
static out_store_t   g_kept;     /* the record last saved */
static unsigned      g_saves;
static bool          g_save_failed;  /* the last save did not land */

static bool bank_armed(const iomcu_state_t *s)
{
    return outputs_driving(&s_outputs) || s->control[LINK_CT_ARM] != 0u;
}
static uint8_t ports_quiet(void)
{
    return (uint8_t)(kst_port_quiet_mask(&s_kst)
                     | hitec_port_quiet_mask(&s_hitec));
}
/* The ports whose pin a wire driver has. */
static uint8_t ports_wire(void)
{
    wire_facts_t f[WIRE_COUNT];
    memset(f, 0, sizeof(f));
    kst_port_facts(&s_kst, 0u, &f[WIRE_KST]);
    hitec_port_facts(&s_hitec, 0u, &f[WIRE_HITEC]);
    return wire_pins(f);
}
static bool update_hw_holds_arm(void) { return g_update; }
static bool out_store_failed(void) { return g_save_failed; }

/* ports_bind() and prog_port_bound() of iomcu_pages.c. */
static void ports_apply(void)
{
    uint8_t pin[LINK_PG_PORTS_MAX];
    uint16_t hz[LINK_PG_PORTS_MAX];
    const uint8_t wire = ports_wire();
    for (uint8_t i = 0; i < LINK_PG_PORTS_MAX; ++i) {
        pin[i] = ((wire & (1u << i)) != 0u) ? (uint8_t)PROG_PORT_NO_PIN
                                            : prog_port_pin(&s_prog, i);
        hz[i] = prog_port_port_hz(&s_prog, i);
    }
    outputs_hw_ports(pin, hz, prog_port_parked(&s_prog), 0u,
                     (uint8_t)PROG_PORT_CHANNEL0);
    prog_port_bound(&s_prog, (uint8_t)(outputs_hw_ports_bound() | wire));
}

static void save_outputs(const iomcu_state_t *s)
{
    (void)s;
    memset(&g_kept, 0, sizeof(g_kept));
    prog_port_kept(&s_prog, g_kept.prog);
    g_kept.prog_func = prog_port_kept_func(&s_prog);
    sense_map_kept(&s_sense, g_kept.sense_map, &g_kept.sense_map_set);
    g_kept.order = (outbind_rbmod_rev() == OUTBIND_RBMOD_V1)
                       ? OUT_STORE_ORDER_V1 : OUT_STORE_ORDER_POSITIONS;
    ++g_saves;
}

static void prog_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    prog_port_read(&s_prog, off, n, out);
}

static bool g_prog_refuses;      /* the silicon refuses a write of pins */

static uint8_t prog_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    (void)ctx;
    if (!board_fix_write_ok(outbind_roles(RBMOD), LINK_PAGE_PROG, off, n, in)
        || (g_prog_refuses && off >= (uint8_t)LINK_PG_PORT0)) {
        return LINK_NACK_BAD_VALUE;
    }
    const uint8_t nack = prog_port_write(&s_prog, off, n, in, &s_outputs, 0u,
                                         bank_armed(&s_state)
                                             || ports_quiet() != 0u, 0u);
    if (nack == 0u) {
        ports_apply();
    }
    return nack;
}

static void sense_map_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sense_map_read(&s_sense, off, n, out);
}

static uint8_t sense_map_wr(void *ctx, uint8_t off, uint8_t n,
                            const uint16_t *in)
{
    (void)ctx;
    return sense_map_write(&s_sense, off, n, in, &s_outputs, 0u);
}

static void board_rev_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
static uint8_t board_rev_write(void *ctx, uint8_t off, uint8_t n,
                               const uint16_t *in);

/* NOLINTNEXTLINE(bugprone-suspicious-include) */
#include "../../firmware/iomcu/src/iomcu_board.c"
#include "rbmod_told.h"

/* The start of main.c with the record @p kept. */
static void iomcu_start(const out_store_t *kept)
{
    static out_store_t rec;
    rec = *kept;
    outputs_hw_init();
    memset(g_pulses, 0, sizeof(g_pulses));
    memset(g_bound, 0, sizeof(g_bound));
    memset(g_parked, 0, sizeof(g_parked));
    memset(&s_state, 0, sizeof(s_state));
    memset(&s_kst, 0, sizeof(s_kst));
    memset(&s_hitec, 0, sizeof(s_hitec));
    memset(&s_rx_port, 0, sizeof(s_rx_port));
    memset(&s_bustel, 0, sizeof(s_bustel));
    g_update = false;
    g_prog_refuses = false;
    outputs_init(&s_outputs, 0u);
    supply_page_init(&s_supply);
    sense_page_init(&s_sense);
    prog_supply_init(&s_psup, 21u, PROG_SUPPLY_CARRIER_MV);
    prog_port_init(&s_prog, LINK_PG_PORTS_MAX);
    outbind_rbmod_rev_set(rbmod_order_rev(&rec));
    (void)rbmod_order_store(&rec);
    board_fix_store(outbind_roles(RBMOD), &rec);
    CHECK_EQ(sense_map_restore(&s_sense, rec.sense_map, rec.sense_map_set,
                               &s_outputs, 0u), 0u);
    prog_port_restore_fn(&s_prog, rec.prog, rec.prog_func, &s_outputs, 0u);
    ports_apply();
}

/* A carrier fresh from the shop: nothing kept, V2. */
static void iomcu_new(void)
{
    static out_store_t rec;
    out_store_cfg_defaults(&rec);
    rec.order = OUT_STORE_ORDER_POSITIONS;
    iomcu_start(&rec);
    g_saves = 0u;
}

static uint8_t set_rev(uint16_t rev)
{
    return board_rev_write(&s_state, LINK_BR_REV, 1u, &rev);
}

static uint16_t get_rev(void)
{
    uint16_t v = 0u;
    board_rev_read(&s_state, LINK_BR_REV, 1u, &v);
    return v;
}

/* Every pin of J1 is a parked port's, and no other pin is held. */
static void j1_parked(void)
{
    for (unsigned g = 0; g < 48u; ++g) {
        const bool j1 = g == 0u || g == 13u || g == 14u || g == 15u;
        CHECK_EQ(g_parked[g], j1);
        CHECK(!g_bound[g]);
    }
}

/* ------------------------------------------------- the panel around it */

static board_rev_link_t g_link;
static bool             g_asked;
static uint8_t          g_ask_port;
static uint16_t         g_ask_fn;

static bool take_ask(uint8_t seq, uint8_t port, prog_link_ask_kind_t kind,
                     uint16_t value)
{
    (void)seq;
    CHECK_EQ(kind, PROG_LINK_ASK_FUNC);
    g_asked = true;
    g_ask_port = port;
    g_ask_fn = value;
    return true;
}

/* The control task's exchanges of the BOARD page until none is owed, and the
 * UI's frame. */
static void link_serve(void)
{
    bool write;
    uint16_t v;
    while (board_rev_link_next(&g_link, &write, &v)) {
        if (write) {
            board_rev_link_written(&g_link, true, set_rev(v));
        } else {
            (void)board_rev_link_read(&g_link, true, get_rev());
        }
    }
    (void)ui_board_rev_step(board_rev_link_view(&g_link).rev, NULL);
}

/* The PROG page to the screens. */
static void view(void)
{
    port_view_t v;
    port_view_unknown(&v);
    v.count = LINK_PG_PORTS_MAX;
    v.has_func = true;
    for (uint8_t n = 0; n < LINK_PG_PORTS_MAX; ++n) {
        v.pin[n] = prog_port_pin(&s_prog, n);
        v.func[n] = prog_port_func(&s_prog, n);
    }
    port_view_set(&v);
}

/* A new panel linked to the IOmcu, PROG 5V on, @p proto on J2-1 or none. */
static void panel_start(const char *proto)
{
    fresh();
    settings_init();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    for (uint8_t i = 0; proto != NULL && i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, proto) == 0) {
            outbind_set_proto(&b, i);
            CHECK(outbind_toggle(&b, outbind_index_of(RBMOD, 1u)));
        }
    }
    outputs_screen_set_binding(&b);
    ui_board_set(RBMOD);
    prog_choice_reset();
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    port_view_set_ask(take_ask);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
    prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
    board_rev_link_init(&g_link);
    board_rev_link_came_up(&g_link, RBMOD, LINK_PROTOCOL_MINOR, false);
    link_serve();
    view();
}

/* prog_choice's asks carried to the IOmcu until it asks no more. */
static void choose(uint8_t port)
{
    CHECK(prog_choice_pick(port));
    for (unsigned k = 0; k < 8u; ++k) {
        g_asked = false;
        prog_choice_tick(k);
        if (!g_asked) {
            return;
        }
        CHECK_EQ(prog_write(&s_state, LINK_PG_FUNC(g_ask_port), 1u, &g_ask_fn),
                 0u);
        port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
        view();
    }
    T_FAIL("%s", "the asks do not end");
}

/* The tester drives port @p port for 100ms, ARMED; SAFE again. */
static void drive(uint8_t port)
{
    const uint16_t pulse[2] = { (uint16_t)(1u << (port - 1u)), port };
    CHECK(prog_choice_want_pwm());
    CHECK_EQ(prog_choice_want_target(), port);
    CHECK_EQ(prog_write(&s_state, (uint8_t)LINK_PG_PWM, 2u, pulse), 0u);
    outputs_hw_ports_drive(prog_port_pwm(&s_prog));
    (void)outputs_arm(&s_outputs, true, 0u);
    for (unsigned ms = 1; ms <= 100u; ++ms) {
        pico_stub_us += 1000u;
        outputs_step(&s_outputs, ms);
        outputs_hw_service(&s_outputs);
    }
    (void)outputs_arm(&s_outputs, false, 0u);
}

/* Pulses on @p gpio and on no other pin. */
static void pulses_only_on(unsigned gpio)
{
    for (unsigned g = 0; g < 48u; ++g) {
        CHECK_EQ(g_pulses[g] != 0u, g == gpio);
    }
}

/* ------------------------------------------------------------ the cases */

TEST_CASE(prog_port_1_pulses_on_gpio_15_on_v1_and_nowhere_else)
{
    iomcu_new();
    panel_start(NULL);
    CHECK(board_rev_link_ask(&g_link, OUTBIND_RBMOD_V1));
    link_serve();
    view();
    CHECK_EQ(get_rev(), LINK_BR_V1);
    CHECK_EQ(board_rev_link_view(&g_link).rev, OUTBIND_RBMOD_V1);
    j1_parked();
    choose(1u);
    drive(1u);
    pulses_only_on(15u);
    /* And each other port on its own position's GPIO. */
    static const uint8_t k_v1[4] = { 15u, 0u, 13u, 14u };
    static const uint8_t k_v2[4] = { 0u, 13u, 14u, 15u };
    for (uint8_t p = 1; p <= 4u; ++p) {
        iomcu_new();
        CHECK_EQ(set_rev(LINK_BR_V1), 0u);
        panel_start(NULL);
        choose(p);
        drive(p);
        pulses_only_on(k_v1[p - 1u]);
        /* V2, as before. */
        iomcu_new();
        panel_start(NULL);
        choose(p);
        drive(p);
        pulses_only_on(k_v2[p - 1u]);
    }
}

/* What a person reads, sees lit and taps on the panel, and the pin that then
 * pulses on the IOmcu: row n of the list is J1-n, the position the drawing
 * lights, and the GPIO of the nth plug from the left. */
TEST_CASE(the_row_named_j1_n_pulses_the_nth_plug_from_the_left_alone)
{
    static const uint8_t k_left[2][4] = { { 14u, 13u, 0u, 15u },
                                          { 15u, 14u, 13u, 0u } };
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        for (unsigned row = 0u; row < 4u; ++row) {
            char want[24], got[24];
            iomcu_new();
            if (rev == OUTBIND_RBMOD_V1) {
                CHECK_EQ(set_rev(LINK_BR_V1), 0u);
            }
            panel_start(NULL);
            rbmod_told();
            const uint8_t port = port_order_port(row, LINK_PG_PORTS_MAX);
            port_name_listed(port, got, sizeof(got));
            (void)snprintf(want, sizeof(want), "J1-%u PROG PORT", row + 1u);
            CHECK_STR_EQ(got, want);
            CHECK_EQ(ports_view_lit_port(port), PORTS_J1(row + 1u));
            choose(port);
            drive(port);
            pulses_only_on(k_left[rev - 1u][row]);
        }
    }
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

/* The wire drivers: what they took, and a clock. */
static uint8_t  g_taken[4];
static unsigned g_takes;

static uint8_t hw_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return prog_port_wire_pin(&s_prog, port, outputs_hw_ports_bound());
}
static bool took(uint8_t pin)
{
    ports_apply();                  /* the pin leaves the port layer */
    CHECK(!g_parked[pin] && !g_bound[pin]);
    if (g_takes < 4u) {
        g_taken[g_takes] = pin;
    }
    ++g_takes;
    return true;
}
static bool kst_take(void *ctx, uint8_t port, uint8_t pin)
{
    (void)ctx;
    CHECK_EQ(port, 0u);
    return took(pin);
}
static bool hitec_take(void *ctx, uint8_t port, uint8_t pin, uint8_t family,
                       uint8_t dr, uint8_t rx)
{
    (void)ctx;
    (void)family;
    (void)dr;
    (void)rx;
    CHECK_EQ(port, 0u);
    return took(pin);
}
static void hw_none(void *ctx) { (void)ctx; }
static bool kst_start(void *ctx, const kst_frame_t *f, uint32_t window_ns)
{
    (void)ctx;
    (void)f;
    (void)window_ns;
    return true;
}
static bool kst_poll(void *ctx, kst_capture_t *out)
{
    (void)ctx;
    (void)out;
    return false;
}
static bool hitec_start(void *ctx, const hitec_xfer_t *x)
{
    (void)ctx;
    (void)x;
    return true;
}
static bool hitec_poll(void *ctx, hitec_capture_t *out)
{
    (void)ctx;
    (void)out;
    return false;
}
static uint32_t hw_us(void *ctx)
{
    (void)ctx;
    return (uint32_t)pico_stub_us;
}

/* V1, PROG PORT 1 chosen; a session's ports beside it stay parked. */
static void v1_port_1(void)
{
    iomcu_new();
    CHECK_EQ(set_rev(LINK_BR_V1), 0u);
    panel_start(NULL);
    choose(1u);
    g_takes = 0u;
}

static void one_take_of_gpio_15(void)
{
    CHECK_EQ(g_takes, 1u);
    CHECK_EQ(g_taken[0], 15u);
    CHECK(g_parked[0] && g_parked[13] && g_parked[14]);
    CHECK(!g_parked[15] && !g_bound[15]);
}

TEST_CASE(a_kst_session_on_prog_port_1_takes_gpio_15_on_v1)
{
    v1_port_1();
    const kst_port_hw_t hw = {
        .ports = LINK_PG_PORTS_MAX, .pin = hw_pin, .take = kst_take,
        .give = hw_none, .driver = { NULL, kst_start, kst_poll, hw_us },
    };
    CHECK(kst_port_init(&s_kst, &hw));
    kst_port_step(&s_kst, true, false, 0u);
    const uint16_t in[4] = {
        LINK_KS_W_CMD_OF(LINK_KST_OP_ENTER, prog_choice_port() - 1u), 1u, 0u,
        0u };
    CHECK_EQ(kst_port_write(&s_kst, 0u, 4u, in, 0u), 0u);
    for (unsigned ms = 1; ms < 5000u && g_takes == 0u; ++ms) {
        pico_stub_us += 1000u;
        kst_port_step(&s_kst, true, false, ms);
    }
    one_take_of_gpio_15();
    /* And the version does not change under it. */
    CHECK_EQ(set_rev(LINK_BR_V2), LINK_NACK_BUSY);
    CHECK_EQ(get_rev(), LINK_BR_V1);
}

TEST_CASE(a_hitec_session_on_prog_port_1_takes_gpio_15_on_v1)
{
    v1_port_1();
    const hitec_port_hw_t hw = {
        .ports = LINK_PG_PORTS_MAX, .pin = hw_pin, .take = hitec_take,
        .give = hw_none, .abort = hw_none,
        .driver = { NULL, hitec_start, hitec_poll, hw_us },
    };
    CHECK(hitec_port_init(&s_hitec, &hw));
    hitec_port_step(&s_hitec, true, false, 0u);
    uint16_t st[LINK_HT_W_STAGED] = { 0u };
    st[0] = LINK_HT_LINE_OF(HITEC_CLASSIC, HITEC_DRIVE_OPEN_DRAIN);
    CHECK_EQ(hitec_port_write(&s_hitec, LINK_HT_W_LINE, LINK_HT_W_STAGED, st,
                              0u), 0u);
    const uint16_t in[4] = {
        LINK_HT_W_CMD_OF(LINK_HITEC_OP_OPEN, prog_choice_port() - 1u), 1u, 0u,
        link_regs_crc(st, LINK_HT_W_STAGED) };
    CHECK_EQ(hitec_port_write(&s_hitec, 0u, 4u, in, 0u), 0u);
    for (unsigned ms = 1; ms < 5000u && g_takes == 0u; ++ms) {
        pico_stub_us += 1000u;
        hitec_port_step(&s_hitec, true, false, ms);
    }
    one_take_of_gpio_15();
    CHECK_EQ(set_rev(LINK_BR_V2), LINK_NACK_BUSY);
    CHECK_EQ(get_rev(), LINK_BR_V1);
}

/* Port @p port's slew, which the case sets to 100 + its GPIO. */
static uint16_t slew(uint8_t port)
{
    uint16_t v = 0u;
    prog_read(NULL, LINK_PG_REG(port, LINK_PG_SLEW), 1u, &v);
    return v;
}

static uint16_t watch(unsigned c)
{
    uint16_t v = 0u;
    sense_map_rd(NULL, (uint8_t)LINK_SM_WATCH(c), 1u, &v);
    return v;
}

/* Every port on @p pins, its slew that of its GPIO, 0x41's CH1 to CH3 on the
 * ports of GPIO 0, 13 and 15. */
static void wires_kept(const uint8_t *pins)
{
    static const uint8_t k_watched[3] = { 0u, 13u, 15u };
    for (uint8_t n = 0; n < 4u; ++n) {
        CHECK_EQ(prog_port_pin(&s_prog, n), pins[n]);
        CHECK_EQ(slew(n), 100u + pins[n]);
        CHECK_EQ(prog_port_func(&s_prog, n), LINK_PG_FN_NONE);
        for (unsigned c = 0; c < 3u; ++c) {
            if (pins[n] == k_watched[c]) {
                CHECK_EQ(watch(3u + c), LINK_SM_WATCH_PORT(n));
            }
        }
    }
    j1_parked();
}

TEST_CASE(a_change_and_back_keeps_every_value_on_its_gpio)
{
    static const uint8_t k_v1[4] = { 15u, 0u, 13u, 14u };
    static const uint8_t k_v2[4] = { 0u, 13u, 14u, 15u };
    iomcu_new();
    for (uint8_t n = 0; n < 4u; ++n) {
        const uint16_t v = (uint16_t)(100u + k_v2[n]);
        CHECK_EQ(prog_write(&s_state, LINK_PG_REG(n, LINK_PG_SLEW), 1u, &v),
                 0u);
    }
    uint16_t map[LINK_SM_KEPT];
    sense_map_rd(NULL, 0u, (uint8_t)LINK_SM_KEPT, map);
    map[LINK_SM_ENABLE] = 3u;
    static const uint8_t k_port[3] = { 0u, 1u, 3u };
    for (unsigned c = 0; c < 3u; ++c) {
        map[LINK_SM_SHUNT(3u + c)] = 1000u;
        map[LINK_SM_WATCH(3u + c)] = (uint16_t)LINK_SM_WATCH_PORT(k_port[c]);
    }
    CHECK_EQ(sense_map_wr(NULL, 0u, (uint8_t)LINK_SM_KEPT, map), 0u);
    /* Port 1 SERVO PWM, its pulse on and the tester on it. */
    const uint16_t pwm = LINK_PG_FN_SERVO_PWM;
    const uint16_t on[2] = { 1u, 1u };
    CHECK_EQ(prog_write(&s_state, LINK_PG_FUNC(0u), 1u, &pwm), 0u);
    CHECK_EQ(prog_write(&s_state, (uint8_t)LINK_PG_PWM, 2u, on), 0u);

    CHECK_EQ(set_rev(LINK_BR_V1), 0u);
    wires_kept(k_v1);
    CHECK_EQ(prog_port_pwm(&s_prog), 0u);
    CHECK_EQ(prog_port_target(&s_prog), 0u);
    CHECK_EQ(g_kept.order, OUT_STORE_ORDER_V1);
    /* The value in force again: taken, nothing moves or is saved. */
    g_saves = 0u;
    CHECK_EQ(set_rev(LINK_BR_V1), 0u);
    CHECK_EQ(g_saves, 0u);
    wires_kept(k_v1);
    /* The IOmcu starts again: V1 and the same wires, twice. */
    for (unsigned k = 0; k < 2u; ++k) {
        static out_store_t rec;
        rec = g_kept;
        iomcu_start(&rec);
        CHECK_EQ(get_rev(), LINK_BR_V1);
        wires_kept(k_v1);
        save_outputs(&s_state);
    }
    CHECK_EQ(set_rev(LINK_BR_V2), 0u);
    wires_kept(k_v2);
    CHECK_EQ(g_kept.order, OUT_STORE_ORDER_POSITIONS);
}

TEST_CASE(a_change_is_refused_with_busy_unless_the_bench_is_at_rest)
{
    iomcu_new();
    s_state.control[LINK_CT_ARM] = 1u;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    /* The value in force is no change. */
    CHECK_EQ(set_rev(LINK_BR_V2), 0u);
    s_state.control[LINK_CT_ARM] = 0u;
    (void)outputs_arm(&s_outputs, true, 0u);
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    (void)outputs_arm(&s_outputs, false, 0u);
    s_rx_port.state = (uint8_t)LINK_RX_RUN;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    memset(&s_rx_port, 0, sizeof(s_rx_port));
    s_bustel.state = (uint8_t)LINK_BT_RUN;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    memset(&s_bustel, 0, sizeof(s_bustel));
    s_supply.regs[LINK_SP_OUTPUT] = 1u;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    s_supply.regs[LINK_SP_OUTPUT] = 0u;
    s_psup.output = true;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    s_psup.output = false;
    s_psup.drive = true;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    s_psup.drive = false;
    g_update = true;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BUSY);
    g_update = false;
    CHECK_EQ(set_rev(0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_rev(3u), LINK_NACK_BAD_VALUE);
    const uint16_t two[2] = { 1u, 1u };
    CHECK_EQ(board_rev_write(&s_state, 0u, 2u, two), LINK_NACK_BAD_RANGE);
    CHECK_EQ(board_rev_write(&s_state, 1u, 1u, two), LINK_NACK_BAD_RANGE);
    CHECK_EQ(board_rev_write(&s_state, 0u, 0u, two), 0u);
    /* The silicon refuses the pins: V2 stands, on its pins. */
    g_prog_refuses = true;
    CHECK_EQ(set_rev(LINK_BR_V1), LINK_NACK_BAD_VALUE);
    g_prog_refuses = false;
    CHECK_EQ(g_saves, 0u);
    /* The version in force again saves only where the last save failed. */
    CHECK_EQ(set_rev(LINK_BR_V2), 0u);
    CHECK_EQ(g_saves, 0u);
    g_save_failed = true;
    CHECK_EQ(set_rev(LINK_BR_V2), 0u);
    CHECK_EQ(g_saves, 1u);
    g_save_failed = false;
    CHECK_EQ(get_rev(), LINK_BR_V2);
    CHECK_EQ(prog_port_pin(&s_prog, 0u), 0u);
    j1_parked();
    CHECK_EQ(set_rev(LINK_BR_V1), 0u);
}

/* The silicon gives the ports no pins of the version asked for: the version,
 * the pins and the watches stay, PWM and TARGET are at 0, and the panel says
 * refused and keeps its numbers. */
TEST_CASE(a_refused_rebind_leaves_the_version_and_drives_nothing)
{
    iomcu_new();
    panel_start(NULL);
    choose(1u);
    uint16_t map[LINK_SM_KEPT];
    sense_map_rd(NULL, 0u, (uint8_t)LINK_SM_KEPT, map);
    map[LINK_SM_ENABLE] = 3u;
    map[LINK_SM_SHUNT(3u)] = 1000u;
    map[LINK_SM_WATCH(3u)] = (uint16_t)LINK_SM_WATCH_PORT(0u);
    CHECK_EQ(sense_map_wr(NULL, 0u, (uint8_t)LINK_SM_KEPT, map), 0u);
    const uint16_t on[2] = { 1u, 1u };
    CHECK_EQ(prog_write(&s_state, (uint8_t)LINK_PG_PWM, 2u, on), 0u);
    CHECK_EQ(prog_port_target(&s_prog), 1u);

    bool write = false;
    uint16_t v = 0u;
    CHECK(board_rev_link_ask(&g_link, OUTBIND_RBMOD_V1));
    CHECK(board_rev_link_next(&g_link, &write, &v) && write);
    g_prog_refuses = true;
    const uint8_t nack = set_rev(v);
    g_prog_refuses = false;
    CHECK_EQ(nack, LINK_NACK_BAD_VALUE);
    /* Before the panel's step, which shares the table's version here. */
    CHECK_EQ(get_rev(), LINK_BR_V2);
    board_rev_link_written(&g_link, true, nack);
    link_serve();
    CHECK_EQ(board_rev_link_view(&g_link).state, BOARD_REV_REFUSED);
    CHECK_EQ(board_rev_link_view(&g_link).rev, OUTBIND_RBMOD_V2);
    CHECK_EQ(get_rev(), LINK_BR_V2);
    CHECK_EQ(prog_port_pwm(&s_prog), 0u);
    CHECK_EQ(prog_port_target(&s_prog), 0u);
    CHECK_EQ(prog_port_pin(&s_prog, 0u), 0u);
    CHECK_EQ(prog_port_pin(&s_prog, 3u), 15u);
    CHECK_EQ(watch(3u), LINK_SM_WATCH_PORT(0u));
    CHECK_EQ(g_saves, 0u);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    CHECK_EQ(settings_get_int(SET_RBMOD_REV), OUTBIND_RBMOD_V2);
    /* The next ask goes through. */
    CHECK(board_rev_link_ask(&g_link, OUTBIND_RBMOD_V1));
    link_serve();
    CHECK_EQ(board_rev_link_view(&g_link).state, BOARD_REV_READY);
    CHECK_EQ(watch(3u), LINK_SM_WATCH_PORT(1u));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
}

TEST_CASE(pwm04_refuses_the_port_on_gpio_0_whatever_its_number)
{
    char why[80];
    iomcu_new();
    panel_start("SERVO PWM");
    rbmod_told();
    CHECK(prog_choice_refusal(1u, why, sizeof(why)));
    CHECK_STR_EQ(why, "J1-4 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)");
    CHECK(!prog_choice_refusal(2u, NULL, 0u));
    CHECK_EQ(set_rev(LINK_BR_V1), 0u);
    panel_start("SERVO PWM");
    rbmod_told();
    CHECK(!prog_choice_refusal(1u, NULL, 0u));
    CHECK(prog_choice_refusal(2u, why, sizeof(why)));
    CHECK_STR_EQ(why, "J1-3 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)");
    CHECK(!prog_choice_pick(2u));
    /* GPIO 14 and 15 are slice 7, ports 1 and 4 here: one is chosen. */
    choose(1u);
    CHECK_EQ(prog_port_func(&s_prog, 0u), LINK_PG_FN_SERVO_PWM);
    choose(4u);
    CHECK_EQ(prog_port_func(&s_prog, 0u), LINK_PG_FN_NONE);
    CHECK_EQ(prog_port_func(&s_prog, 3u), LINK_PG_FN_SERVO_PWM);
    CHECK(g_bound[14] && !g_bound[15]);
}

int main(void)
{
    ui_text_set_language(UI_LANG_EN);
    RUN(prog_port_1_pulses_on_gpio_15_on_v1_and_nowhere_else);
    RUN(the_row_named_j1_n_pulses_the_nth_plug_from_the_left_alone);
    RUN(a_kst_session_on_prog_port_1_takes_gpio_15_on_v1);
    RUN(a_hitec_session_on_prog_port_1_takes_gpio_15_on_v1);
    RUN(a_change_and_back_keeps_every_value_on_its_gpio);
    RUN(a_change_is_refused_with_busy_unless_the_bench_is_at_rest);
    RUN(a_refused_rebind_leaves_the_version_and_drives_nothing);
    RUN(pwm04_refuses_the_port_on_gpio_0_whatever_its_number);
    return test_summary("carrier_rev_pins");
}
