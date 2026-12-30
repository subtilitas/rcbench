/**
 * @file
 * @brief The receiver map after a change of the outputs' binding: an entry
 *        belongs to the GPIO of its output, not to the running number of its
 *        bank channel (rxp_map_rekey()).
 *
 * The screen's own path: a tap on OUTPUTS or a reading of the IOmcu.  What an
 * output follows is read as the IOmcu does it, slot to channel to MAP.
 *
 * The second half runs both ends: the panel's screens and its RX_PASS module
 * (rx_pass_link.c), the IOmcu's bank and page (rx_pass.c), and the binding's
 * way between them with its delays, refusals and losses.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "outputs.h"
#include "outputs_screen_rig.h"
#include "rx_pass.h"
#include "rx_pass_link.h"
#include "rbmod_told.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "ui_board.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)
#define REV LINK_RP_MAP_REVERSE

/** @brief J2-1 to J2-4. */
static const uint8_t k_j2[4] = { 1u, 2u, 4u, 5u };

/** @brief @p n pins of @p board as SERVO PWM. */
static outbind_t servos(uint16_t board, const uint8_t *gpio, unsigned n)
{
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, board);
    outbind_set_proto(&b, (uint8_t)proto_row("SERVO PWM"));
    for (unsigned i = 0u; i < n; ++i) {
        CHECK(outbind_toggle(&b, outbind_index_of(board, gpio[i])));
    }
    return b;
}

/** @brief What the IOmcu holds, read by the screen. */
static void reads(const outbind_t *b)
{
    bind_reading_t r;
    read_back(b, &r);
    CHECK_EQ(r.state, BIND_READ_OK);
    outputs_screen_set_reading(&r);
}

/** @brief The map's entry of the output on @p gpio, by the slots of the
 *         binding @p b; 0xFFFF for a pin no servo is on. */
static uint16_t follows_in(const outbind_t *b, uint8_t gpio)
{
    uint16_t slots[LINK_OS_ALL] = { 0 };
    (void)outbind_to_slots(b, slots);
    for (unsigned s = 0u; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &slots[(size_t)s * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_PWM
            && r[LINK_OS_PIN] == gpio) {
            return rxp_map_get(LINK_OS_FIRST(r[LINK_OS_RANGE]));
        }
    }
    return 0xFFFFu;
}

/** @brief The same for the binding on the screen. */
static uint16_t follows(uint8_t gpio)
{
    return follows_in(outputs_screen_binding(), gpio);
}

/** @brief Gives the output on @p gpio its entry. */
static void map(uint8_t gpio, uint16_t entry)
{
    const outbind_t *b = outputs_screen_binding();
    const int k = rxp_cell_channel(b, outbind_index_of(b->board, gpio));
    CHECK(k >= 0);
    CHECK(rxp_map_set((unsigned)k, entry));
}

/** @brief The carrier of version @p rev, its four outputs bound and mapped:
 *         J2-n follows CHn, J2-2 and J2-4 reversed. */
static void four(uint8_t rev)
{
    fresh();
    rxp_ui_feed(NULL);
    rxp_map_reset();
    outbind_rbmod_rev_set(rev);
    ui_board_set(RBMOD);
    rbmod_told();
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    const outbind_t b = servos(RBMOD, k_j2, 4u);
    reads(&b);
    for (unsigned n = 0u; n < 4u; ++n) {
        map(k_j2[n], (uint16_t)((n + 1u) | ((n & 1u) != 0u ? REV : 0u)));
    }
    ui_router_set_alert(NULL);
}

/** @brief Entry J2-@p n was given. */
static uint16_t own(unsigned n)
{
    return (uint16_t)(n | ((n & 1u) == 0u ? REV : 0u));
}

/** @brief A tap on the grid cell of J2-@p n. */
static void tap_j2(unsigned n)
{
    const int col = (int)(n - 1u) / OU_GRID_ROWS;
    const int row = (int)(n - 1u) % OU_GRID_ROWS;
    tap(OU_GRID_X + col * (OU_CELL_W + OU_CELL_GAP) + OU_CELL_W / 2,
        OU_GRID_Y + row * (OU_CELL_H + OU_ROW_GAP) + OU_CELL_H / 2);
}

/** @brief The outputs of @p bound (bit n, J2-n+1) follow their own channel. */
static void own_all(unsigned bound, const char *what)
{
    for (unsigned n = 1u; n <= 4u; ++n) {
        const uint16_t want = (bound >> (n - 1u) & 1u) != 0u ? own(n) : 0xFFFFu;
        const uint16_t got = follows(k_j2[n - 1u]);
        if (got != want) {
            T_FAIL("%s: J2-%u follows 0x%X, want 0x%X", what, n, got, want);
        }
    }
}

TEST_CASE(unbinding_one_output_leaves_the_others_on_their_channels)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        for (unsigned gone = 1u; gone <= 4u; ++gone) {
            char what[24];
            four(rev);
            choose_named("SERVO PWM");
            tap_j2(gone);
            (void)snprintf(what, sizeof(what), "J2-%u unbound", gone);
            own_all(0xFu & ~(1u << (gone - 1u)), what);
            /* Its answer changes nothing more. */
            const outbind_t now = s_last;
            reads(&now);
            own_all(0xFu & ~(1u << (gone - 1u)), what);
        }
    }
}

TEST_CASE(binding_one_more_leaves_the_others_and_starts_without_an_entry)
{
    for (unsigned more = 1u; more <= 4u; ++more) {
        four(OUTBIND_RBMOD_V2);
        choose_named("SERVO PWM");
        tap_j2(more);
        const outbind_t less = s_last;
        reads(&less);
        tap_j2(more);
        for (unsigned n = 1u; n <= 4u; ++n) {
            const uint16_t want = n == more ? 0u : own(n);
            if (follows(k_j2[n - 1u]) != want) {
                T_FAIL("J2-%u bound: J2-%u follows 0x%X, want 0x%X", more, n,
                       follows(k_j2[n - 1u]), want);
            }
        }
    }
}

TEST_CASE(a_change_of_protocol_drops_that_output_alone)
{
    for (unsigned n = 1u; n <= 4u; ++n) {
        four(OUTBIND_RBMOD_V2);
        outbind_t b = *outputs_screen_binding();
        outbind_set_proto(&b, (uint8_t)proto_row("DSHOT300"));
        (void)outbind_toggle(&b, outbind_index_of(RBMOD, k_j2[n - 1u]));
        b.pins[proto_row("SERVO PWM")] &=
            ~(1u << outbind_index_of(RBMOD, k_j2[n - 1u]));
        b.pins[proto_row("DSHOT300")] |=
            1u << outbind_index_of(RBMOD, k_j2[n - 1u]);
        reads(&b);
        for (unsigned i = 1u; i <= 4u; ++i) {
            if (i != n && follows(k_j2[i - 1u]) != own(i)) {
                T_FAIL("J2-%u DSHOT: J2-%u follows 0x%X", n, i,
                       follows(k_j2[i - 1u]));
            }
        }
        unsigned entries = 0u;
        for (unsigned k = 0u; k < 16u; ++k) {
            entries += rxp_map_get(k) != 0u ? 1u : 0u;
        }
        CHECK_EQ(entries, 3u);
    }
}

TEST_CASE(several_changes_in_one_write_keep_each_entry_on_its_output)
{
    /* J2-4 and J2-2 go at once, then J2-4 comes back and J2-1 goes. */
    four(OUTBIND_RBMOD_V2);
    outbind_t b = servos(RBMOD, (const uint8_t[]){ 1u, 4u }, 2u);
    reads(&b);
    own_all(0x5u, "J2-2 and J2-4 gone");
    b = servos(RBMOD, (const uint8_t[]){ 4u, 5u }, 2u);
    reads(&b);
    CHECK_EQ(follows(4u), own(3u));
    CHECK_EQ(follows(5u), 0u);
}

/* A reading that still has the output: the IOmcu did not take the edit. */
TEST_CASE(an_edit_the_iomcu_refuses_gives_the_entry_back)
{
    for (unsigned gone = 1u; gone <= 4u; ++gone) {
        four(OUTBIND_RBMOD_V2);
        const outbind_t before = *outputs_screen_binding();
        choose_named("SERVO PWM");
        tap_j2(gone);
        CHECK(ui_router_alert() != NULL);
        reads(&before);
        own_all(0xFu, "refused");
        /* What a later reading binds again is new. */
        const outbind_t less = servos(RBMOD, (const uint8_t[]){ 1u, 2u, 4u },
                                      3u);
        reads(&less);
        reads(&before);
        CHECK_EQ(follows(5u), 0u);
        CHECK_EQ(follows(1u), own(1u));
    }
}

/* The settings are held while the bench is ARMED: the map stays whole at the
 * binding it is of, and follows at SAFE. */
TEST_CASE(a_binding_read_on_an_armed_bench_is_followed_at_safe)
{
    four(OUTBIND_RBMOD_V2);
    rx_pass_feed_t f;
    memset(&f, 0, sizeof(f));
    f.armed = true;
    rxp_ui_feed(&f);
    const outbind_t less = servos(RBMOD, (const uint8_t[]){ 1u, 2u, 4u }, 3u);
    uint16_t was[16];
    for (unsigned k = 0u; k < 16u; ++k) {
        was[k] = rxp_map_get(k);
    }
    reads(&less);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(rxp_map_get(k), was[k]);
    }
    f.armed = false;
    rxp_ui_feed(&f);
    own_all(0x7u, "SAFE again");
}

/** @brief The bench turns ARMED after this many looks; 0 is SAFE. */
static unsigned s_looks;

static bool armed_in_a_while(void)
{
    return s_looks != 0u && --s_looks == 0u ? (s_looks = 1u, true) : false;
}

/* An ARM lands while the entries are being moved: what is left of the move is
 * made at SAFE, from the map as it was. */
TEST_CASE(an_arm_in_the_middle_of_the_move_mixes_no_two_maps)
{
    const outbind_t less = servos(RBMOD, (const uint8_t[]){ 1u, 2u, 4u }, 3u);
    unsigned split = 0u;

    settings_set_armed(armed_in_a_while);
    for (unsigned n = 1u; n < 24u; ++n) {
        s_looks = 0u;
        four(OUTBIND_RBMOD_V2);
        rx_pass_feed_t f;
        memset(&f, 0, sizeof(f));
        s_looks = n;
        reads(&less);
        const unsigned moved = (rxp_map_get(0u) == own(3u) ? 1u : 0u)
                               + (rxp_map_get(3u) == 0u ? 1u : 0u);
        split += moved == 1u ? 1u : 0u;
        s_looks = 0u;
        rxp_ui_feed(&f);
        own_all(0x7u, "ARMED in between");
        CHECK_EQ(rxp_map_get(3u), 0u);
    }
    CHECK(split > 0u);          /* and a move was cut in two */
    settings_set_armed(NULL);
}

/* The kept map: a start, an image or a file from before has the entries at the
 * channels of the IOmcu's binding.  The first reading moves none. */
TEST_CASE(a_kept_map_means_the_same_outputs_after_a_start)
{
    static const uint8_t k_pico[4] = { 0u, 1u, 2u, 6u };
    for (unsigned part = 0u; part < 3u; ++part) {
        const uint16_t board = part < 2u ? RBMOD
                                         : (uint16_t)OUTBIND_BOARD_PICO_HEADER;
        const uint8_t *pin = part < 2u ? k_j2 : k_pico;
        four(part == 0u ? OUTBIND_RBMOD_V1 : OUTBIND_RBMOD_V2);
        rxp_map_reset();                        /* the panel starts */
        const outbind_t b = servos(board, pin, 4u);
        for (unsigned k = 0u; k < 16u; ++k) {   /* as an older image kept it */
            settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k),
                         k < 4u ? (float)(k + 9u) : 0.0f);
        }
        reads(&b);
        for (unsigned k = 0u; k < 16u; ++k) {
            CHECK_EQ(rxp_map_get(k), k < 4u ? k + 9u : 0u);
        }
        /* The carrier's channel 1 is J2-4, a module's the lowest pin. */
        CHECK_EQ(follows(part < 2u ? 5u : 0u), 9u);
        CHECK_EQ(follows(part < 2u ? 1u : 6u), 12u);
    }
}

/* The receiver list of a pin is of a channel: with the outputs counted anew it
 * closes, and a reading of the same binding leaves it open. */
TEST_CASE(the_receiver_list_closes_when_the_channels_move)
{
    four(OUTBIND_RBMOD_V2);
    const outbind_t same = *outputs_screen_binding();
    const gfx_rect_t r = gfx_rect_make(100, 100, 200, 48);
    CHECK(rx_pick_open(1u, outbind_index_of(RBMOD, 4u), r,
                       gfx_rect_make(0, 0, RIG_W, RIG_H)));
    reads(&same);
    CHECK(rx_pick_is_open());
    const outbind_t less = servos(RBMOD, (const uint8_t[]){ 1u, 2u, 4u }, 3u);
    reads(&less);
    CHECK(!rx_pick_is_open());
}

/* An entry a loaded file has for a channel without an output. */
TEST_CASE(an_entry_of_no_output_leaves_with_the_next_binding)
{
    four(OUTBIND_RBMOD_V2);
    CHECK(rxp_map_set(7u, 9u));
    const outbind_t same = *outputs_screen_binding();
    CHECK_EQ(rxp_map_rekey(&same, true), 1u);
    CHECK_EQ(rxp_map_get(7u), 0u);
    own_all(0xFu, "the others");
}

/* A copy of an S.BUS channel is no output the pass-through feeds: the IOmcu
 * refuses a map that names it. */
TEST_CASE(an_output_that_becomes_a_copy_of_the_s_bus_line_leaves_the_map)
{
    four(OUTBIND_RBMOD_V2);
    outbind_set_sbus(true);
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    b.pins[proto_row("S.BUS")] = 1u << outbind_index_of(RBMOD, 5u);
    b.pins[OUTBIND_PROTO_COPY] = 1u << outbind_index_of(RBMOD, 4u);
    b.copy_ch[outbind_index_of(RBMOD, 4u)] = 3u;
    CHECK_EQ(rxp_cell_channel(&b, outbind_index_of(RBMOD, 4u)), -1);
    reads(&b);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(rxp_map_get(k), 0u);
    }
    outbind_set_sbus(false);
}

/* ------------------------------------------------------------- both ends */

/** @brief The IOmcu. */
static struct {
    outputs_t o;
    rx_pass_t p;
    outbind_t b;            /**< the binding in force */
} far;

/** @brief The panel's control task. */
static struct {
    rx_pass_link_t l;
    outbind_t queue[16];    /**< the edits on their way */
    unsigned  queued;
    bool      refuse;       /**< the IOmcu takes no binding */
    bool      mute;         /**< a reading of the binding fails */
    bool      fresh;        /**< a reading the screens have not taken */
    bind_reading_t r;
    uint32_t  no;
    uint32_t  ms;
} ctl;

/** @brief The page as the IOmcu serves it. */
static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    const rx_pass_ctx_t c = { false, true, (uint8_t)RXBUS_SBUS };
    (void)ctx;
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        const uint8_t nack = rx_pass_write(&far.p, x->off, x->n, x->regs, &c,
                                           ctl.ms);
        return nack == 0u ? RX_LINK_ACK : (int)nack;
    }
    rx_pass_read(&far.p, x->off, x->n, regs, ctl.ms);
    return RX_LINK_ACK;
}

/** @brief The binding put into the bank. */
static void far_bind(const outbind_t *b)
{
    uint16_t slots[LINK_OS_ALL] = { 0 }, cc[LINK_CC_ALL] = { 0 };
    far.b = *b;
    outbind_to_chan_cfg(b, cc, 1000u, 2000u);
    (void)outbind_to_slots(b, slots);
    outputs_chan_cfg_apply(&far.o, cc);
    outputs_slots_apply(&far.o, slots);
}

/** @brief The outputs read back, as read_outputs_binding() posts them. */
static void ctl_read(void)
{
    ctl.no = rx_pass_link_rebound(&ctl.l);
    if (ctl.mute) {
        (void)bind_link_classify(&ctl.r, RBMOD, NULL, NULL);
    } else {
        read_back(&far.b, &ctl.r);
    }
    ctl.fresh = true;
}

/** @brief The screens' binding to the control task. */
static void queue(const outbind_t *b)
{
    if (ctl.queued < sizeof(ctl.queue) / sizeof(ctl.queue[0])) {
        ctl.queue[ctl.queued++] = *b;
    }
}

/** @brief What each output the IOmcu drives follows is its own channel or
 *         none, whenever an ARM would be taken now. */
static void armed_is_right(const char *what)
{
    if (!rx_pass_link_arm_ok(&ctl.l)) {
        return;
    }
    for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
        const out_slot_t *o = &far.o.slot[s];
        if (o->driver != OUT_DRIVER_PWM || o->first_channel >= 16u) {
            continue;
        }
        const uint16_t e = far.p.map[o->first_channel];
        unsigned n = 1u;
        while (n < 4u && k_j2[n - 1u] != o->pin) {
            ++n;
        }
        if (e != 0u && e != own(n)) {
            T_FAIL("%s, %ums: J2-%u would follow 0x%X", what, ctl.ms, n, e);
        }
    }
}

/** @brief One pass of the control task, in panel_rx.c's order.  @param drain
 *         it takes the edits queued. */
static void ctl_pass(bool drain, const char *what)
{
    uint16_t map[LINK_RP_CHANNELS];
    ctl.ms += 5u;
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 0u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    armed_is_right(what);
    for (unsigned i = 0u; drain && i < ctl.queued; ++i) {
        (void)rx_pass_link_rebound(&ctl.l);
        if (!ctl.refuse) {
            far_bind(&ctl.queue[i]);
        }
        armed_is_right(what);
        ctl_read();
        armed_is_right(what);
    }
    ctl.queued = drain ? 0u : ctl.queued;
    rx_pass_step(&far.p, true, ctl.ms);
    (void)rx_pass_link_service(&ctl.l, ctl.ms, true, true, xchg, NULL);
    armed_is_right(what);
}

/** @brief One frame of the screens: the reading taken. */
static void ui_frame(void)
{
    rx_pass_feed_t f;
    rx_pass_link_feed(&ctl.l, &f);
    rxp_ui_feed(&f);
    if (ctl.fresh) {
        ctl.fresh = false;
        outputs_screen_set_reading(&ctl.r);
        if (ctl.r.state == BIND_READ_OK) {
            rxp_map_confirm(ctl.no);
        }
    }
}

static uint32_t no_stops(void) { return 0u; }

/** @brief Both ends up, four outputs mapped, the pass-through on. */
static void bench(void)
{
    four(OUTBIND_RBMOD_V2);
    memset(&far, 0, sizeof(far));
    memset(&ctl, 0, sizeof(ctl));
    ctl.ms = 1000u;
    outputs_init(&far.o, ctl.ms);
    rx_pass_init(&far.p, &far.o);
    far_bind(outputs_screen_binding());
    rx_pass_link_init(&ctl.l);
    rx_pass_link_set_stop_source(&ctl.l, no_stops);
    rx_pass_link_came_up(&ctl.l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    outputs_screen_set_apply(queue);
    rxp_map_publish();
    ctl_read();
    uint16_t map[LINK_RP_CHANNELS];
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    ctl_pass(true, "start");
    CHECK(!rx_pass_link_arm_ok(&ctl.l));    /* the screens have not read */
    ui_frame();
    for (int i = 0; i < 40; ++i) {
        ctl_pass(true, "start");
    }
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    choose_named("SERVO PWM");
}

/** @brief Passes and frames until the ends agree. */
static void settle(const char *what)
{
    ctl.refuse = false;
    ctl.mute = false;
    ctl_read();
    for (int i = 0; i < 60; ++i) {
        ctl_pass(true, what);
        ui_frame();
    }
    if (!rx_pass_link_arm_ok(&ctl.l)) {
        T_FAIL("%s: no ARM after 300ms", what);
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        CHECK_EQ(far.p.map[k], rxp_map_get(k));
    }
}

/* Unbinding J2-4 with the pass-through on, step by step. */
TEST_CASE(no_arm_is_taken_between_the_new_binding_and_the_new_map)
{
    bench();
    tap_j2(4u);
    CHECK_EQ(ctl.queued, 1u);
    CHECK(!rx_pass_link_arm_ok(&ctl.l));    /* within the pass, too */
    /* The edit is on its way: the IOmcu has both of the old, and no ARM is
     * taken on the screens' new map. */
    ctl_pass(false, "on its way");
    CHECK(!rx_pass_link_arm_ok(&ctl.l));
    CHECK_EQ(rx_pass_link_map_diff(&ctl.l), 0xFFFFu);
    CHECK_EQ(far.p.map[0], own(4u));
    /* The IOmcu has the new binding, the screens have not read it. */
    ctl_pass(true, "bound");
    ctl_pass(true, "bound");
    CHECK(!rx_pass_link_arm_ok(&ctl.l));
    CHECK_EQ(far.p.map[1], own(3u));        /* the map before: channel 2 */
    /* Read and followed: the map goes over, and an ARM is taken. */
    ui_frame();
    for (int i = 0; i < 4; ++i) {
        ctl_pass(true, "followed");
    }
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    CHECK(far.p.enabled);                   /* it stayed on */
    CHECK_EQ(far.p.map[0], own(3u));
    CHECK_EQ(far.p.map[1], own(2u));
    CHECK_EQ(far.p.map[2], own(1u));
    CHECK_EQ(far.p.map[3], 0u);
    settle("done");
}

/* A binding the IOmcu refuses: the map before is right again. */
TEST_CASE(a_refused_binding_keeps_the_map_the_iomcu_has)
{
    bench();
    ctl.refuse = true;
    tap_j2(4u);
    ctl_pass(true, "refused");
    ui_frame();
    ctl_pass(true, "refused");
    ctl_pass(true, "refused");
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK_EQ(far.p.map[k], own(4u - k));
    }
}

/* No reading of the outputs: no ARM, and an ON ends after 3s. */
TEST_CASE(without_a_reading_no_arm_and_an_on_ends)
{
    bench();
    ctl.mute = true;
    tap_j2(1u);
    for (int i = 0; i < 700; ++i) {
        ctl_pass(true, "unread");
        ui_frame();
        CHECK(!rx_pass_link_arm_ok(&ctl.l));
    }
    CHECK(rx_pass_link_wants_line(&ctl.l));     /* it runs, all SAFE */
    uint16_t map[LINK_RP_CHANNELS];
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 2u, 0u, 0u, map, false, ctl.ms);
    ctl_pass(true, "off");
    ctl_pass(true, "off");
    rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    for (unsigned t = 0u; t < RXP_LINK_OPEN_MS - 5u; t += 5u) {
        ctl_pass(true, "on");
    }
    CHECK(rx_pass_link_wants_line(&ctl.l));
    CHECK(!far.p.enabled);
    ctl_pass(true, "on");
    CHECK(!rx_pass_link_wants_line(&ctl.l));
    CHECK_EQ(ctl.l.reason, RXP_R_MAP);
}

/* The outputs read anew and the map the same: an ON waits for the screens. */
TEST_CASE(an_on_waits_until_the_screens_have_taken_the_reading)
{
    bench();
    uint16_t map[LINK_RP_CHANNELS];
    rx_pass_link_take(&ctl.l, map);
    rx_pass_link_ask(&ctl.l, 2u, 0u, 0u, map, false, ctl.ms);
    ctl_pass(true, "off");
    ctl_pass(true, "off");
    CHECK(!far.p.enabled);
    ctl_read();
    rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false, ctl.ms);
    for (int i = 0; i < 20; ++i) {
        ctl_pass(true, "on");
        CHECK(!far.p.enabled);
    }
    ui_frame();
    ctl_pass(true, "on");
    ctl_pass(true, "on");
    CHECK(far.p.enabled);
}

/* The IOmcu refused the map for an output that was a motor's: read again with
 * a servo there, it is offered the same map again. */
TEST_CASE(a_refused_map_is_offered_again_on_a_new_binding)
{
    bench();
    const outbind_t servo4 = far.b;
    outbind_t motor = servo4;
    const uint32_t j24 = 1u << outbind_index_of(RBMOD, 5u);
    motor.pins[proto_row("SERVO PWM")] &= ~j24;
    motor.pins[proto_row("MOTOR PWM")] |= j24;
    far_bind(&motor);                       /* by another hand */
    for (int i = 0; i < 40; ++i) {
        ctl_pass(true, "motor");
    }
    CHECK_EQ(far.p.map[0], 0u);
    CHECK(ctl.l.map_refused);
    far_bind(&servo4);
    ctl_read();
    ui_frame();
    for (int i = 0; i < 40; ++i) {
        ctl_pass(true, "servo");
    }
    CHECK_EQ(far.p.map[0], own(4u));
    CHECK(rx_pass_link_arm_ok(&ctl.l));
}

/* Edits, passes, frames, refusals and lost readings in any order: never an
 * ARM on a map of another binding, and the ends agree when it is quiet. */
TEST_CASE(in_any_order_no_output_is_armed_on_anothers_channel)
{
    uint32_t seed = 7u;
    unsigned seen = 0u;
    for (unsigned run = 0u; run < 60u; ++run) {
        char what[24];
        (void)snprintf(what, sizeof(what), "run %u", run);
        bench();
        for (unsigned step = 0u; step < 120u; ++step) {
            seed = seed * 1103515245u + 12345u;
            const unsigned r = (seed >> 16) & 0xFFu;
            if (r < 40u && outputs_screen_editable()) {
                tap_j2(1u + (r & 3u));
            } else if (r < 110u) {
                ui_frame();
            } else if (r < 118u) {
                ctl.refuse = !ctl.refuse;
            } else if (r < 122u) {
                ctl.mute = !ctl.mute;
            } else if (r < 130u) {
                ctl_read();
            } else {
                ctl_pass((r & 1u) != 0u, what);
            }
            armed_is_right(what);
            seen += rx_pass_link_arm_ok(&ctl.l) ? 1u : 0u;
        }
        settle(what);
    }
    CHECK(seen > 200u);         /* and an ARM was taken often */
}

int main(void)
{
    RUN(unbinding_one_output_leaves_the_others_on_their_channels);
    RUN(binding_one_more_leaves_the_others_and_starts_without_an_entry);
    RUN(a_change_of_protocol_drops_that_output_alone);
    RUN(several_changes_in_one_write_keep_each_entry_on_its_output);
    RUN(an_edit_the_iomcu_refuses_gives_the_entry_back);
    RUN(a_binding_read_on_an_armed_bench_is_followed_at_safe);
    RUN(an_arm_in_the_middle_of_the_move_mixes_no_two_maps);
    RUN(a_kept_map_means_the_same_outputs_after_a_start);
    RUN(the_receiver_list_closes_when_the_channels_move);
    RUN(an_entry_of_no_output_leaves_with_the_next_binding);
    RUN(an_output_that_becomes_a_copy_of_the_s_bus_line_leaves_the_map);
    RUN(no_arm_is_taken_between_the_new_binding_and_the_new_map);
    RUN(a_refused_binding_keeps_the_map_the_iomcu_has);
    RUN(without_a_reading_no_arm_and_an_on_ends);
    RUN(an_on_waits_until_the_screens_have_taken_the_reading);
    RUN(a_refused_map_is_offered_again_on_a_new_binding);
    RUN(in_any_order_no_output_is_armed_on_anothers_channel);
    return test_summary("rx_map_rekey");
}
