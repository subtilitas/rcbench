/**
 * @file
 * @brief The receiver pass-through on the screens.  See rx_pass_map.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_pass_map.h"

#include <stdio.h>
#include <string.h>

#include "analyser_pass.h"
#include "link_pages_outputs.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "outputs_screen.h"
#include "port_name.h"
#include "port_order.h"
#include "rx_pass_cmd.h"
#include "rx_pick.h"
#include "settings.h"
#include "ui_pinlist.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The bits an entry may use. */
#define ENTRY_MASK 0x1FFu
/** @brief Entries in the map. */
#define ENTRIES LINK_RP_CHANNELS

_Static_assert((ENTRY_MASK & ~(LINK_RP_MAP_CH | LINK_RP_MAP_REVERSE)) == 0u,
               "an entry is the page's MAP register");
_Static_assert(ENTRIES == RXBUS_CH_MAX, "a frame holds the map's channels");
_Static_assert(SET_RXP_MAP15 - SET_RXP_MAP0 + 1 == (int)ENTRIES,
               "one entry a setting");

/** @brief Counts the changes of the map. */
static uint32_t s_map_rev;

uint32_t rxp_map_revision(void)
{
    return s_map_rev;
}

/** @brief The newest report. */
static rx_pass_feed_t s_feed;
/** @brief The receiver's channels in the newest frame of the line, us. */
static uint16_t s_line_us[ENTRIES];
/** @brief Channels in that frame; 0 while the line has no good frame now. */
static uint8_t s_line_n;
/** @brief The bus the frame came on, an rxbus_id_t. */
static uint8_t s_line_bus;

/**
 * @brief Whether an entry is one the page takes.
 * @param entry The entry.
 * @return true for 0 or a receiver channel 1 to 16 with or without reverse.
 */
static bool entry_ok(uint16_t entry)
{
    const uint16_t ch = (uint16_t)(entry & LINK_RP_MAP_CH);

    return (entry & (uint16_t)~ENTRY_MASK) == 0u && ch <= LINK_RP_CHANNELS
           && (ch != 0u || entry == 0u);
}

uint16_t rxp_map_get(unsigned k)
{
    if (k >= ENTRIES) {
        return 0u;
    }
    const int v = settings_get_int((setting_id_t)((unsigned)SET_RXP_MAP0 + k));
    const uint16_t e = (uint16_t)((unsigned)v & ENTRY_MASK);

    return entry_ok(e) ? e : 0u;
}

/** @brief Posts the whole map. */
static void post_all(void)
{
    uint16_t m[ENTRIES];

    for (unsigned k = 0u; k < ENTRIES; ++k) {
        m[k] = rxp_map_get(k);
    }
    rx_pass_map_post(m);
}

/**
 * @brief Keeps and posts an entry on a SAFE bench.
 * @param k     The channel.
 * @param entry The entry.
 * @return true when it is the channel's now.
 */
static bool store(unsigned k, uint16_t entry)
{
    if (k >= ENTRIES || !entry_ok(entry) || !rxp_ui_editable()) {
        return false;
    }
    const setting_id_t id = (setting_id_t)((unsigned)SET_RXP_MAP0 + k);

    settings_set(id, (float)entry);
    if (settings_get_int(id) != (int)entry) {
        return false;                  /* held: the bench is ARMED */
    }
    settings_request_save();
    rx_pass_map_set(k, entry);
    ++s_map_rev;
    return true;
}

bool rxp_map_set(unsigned k, uint16_t entry)
{
    return rxp_map_locked() == NULL && store(k, entry);
}

void rxp_map_settings_changed(setting_id_t id)
{
    if (id >= SET_RXP_MAP0 && id <= SET_RXP_MAP15) {
        const unsigned k = (unsigned)id - (unsigned)SET_RXP_MAP0;

        rx_pass_map_set(k, rxp_map_get(k));
        ++s_map_rev;
    }
}

void rxp_map_publish(void)
{
    post_all();
}

int rxp_cell_channel(const outbind_t *b, uint8_t index)
{
    uint16_t regs[LINK_OS_COUNT];
    const outbind_pin_t *pins;

    if (b == NULL || index >= outbind_pin_count(b->board)) {
        return -1;
    }
    const uint8_t held = outbind_group_of(b, index);

    /* Only a servo's PWM: a throttle channel cannot be mapped, nor one the
     * S.BUS line renders, whose copy the pin carries. */
    if (held == 0u || held >= OUTBIND_PROTOS || held == OUTBIND_PROTO_COPY
        || outbind_protos()[held].driver != OUT_DRIVER_PWM
        || outbind_protos()[held].role != OUT_ROLE_SURFACE) {
        return -1;
    }
    pins = outbind_pins(b->board);
    (void)outbind_to_slots(b, regs);
    for (unsigned s = 0u; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &regs[(size_t)s * LINK_OS_STRIDE];
        const unsigned first = LINK_OS_FIRST(r[LINK_OS_RANGE]);

        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_PWM
            && r[LINK_OS_PIN] == pins[index].gpio
            && LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 1u
            && first < RXP_UI_CHANNELS) {
            return (int)first;
        }
    }
    return -1;
}

/** @brief GPIOs a binding can name: the RP2350B's 48, and room. */
#define GPIOS 64u

/** @brief The type of s_of. */
typedef struct {
    outbind_t keyed;   /**< the binding whose channels the entries stand at    */
    bool      have;    /**< there is one: a binding was read since the start   */
    uint16_t  gone[GPIOS]; /**< by GPIO: the entry an edit took out that no
                            reading has confirmed yet; 0 for none              */
    outbind_t next;    /**< a binding that came while the map was held         */
    bool      waits;   /**< there is one                                       */
    uint16_t  held[ENTRIES]; /**< while one waits: the entries at the channels
                            of `keyed`; the settings can hold a part of the
                            move, as an ARM can land in the middle of it       */
    bool      next_read; /**< and it is a reading                              */
    uint32_t  number;  /**< the reading the map follows; 0 after an edit       */
} map_of_t;

/** @brief Which outputs the kept map is of. */
static map_of_t s_of;

/**
 * @brief An entry at the channels of the binding the map is of.
 * @param k Bank channel, 0 to ENTRIES - 1.
 * @return The entry.
 */
static uint16_t keyed_entry(unsigned k)
{
    return s_of.waits ? s_of.held[k] : rxp_map_get(k);
}

/**
 * @brief The map for binding @p b: each entry from its output's channel in
 *        the binding it stands at to its channel in @p b.
 * @param b      The binding.
 * @param read   The IOmcu has it; else a screen's edit.
 * @param out    Receives the map.
 * @param gone   Receives what is kept for a reading that takes the edit back.
 * @return The outputs with an entry that @p b does not drive as a servo's PWM.
 */
static unsigned carried(const outbind_t *b, bool read, uint16_t out[ENTRIES],
                        uint16_t gone[GPIOS])
{
    uint16_t by_gpio[GPIOS] = { 0u };
    bool was[GPIOS] = { false };
    bool placed[ENTRIES] = { false };   /* the entry is some output's */
    unsigned dropped = 0u;

    memset(out, 0, ENTRIES * sizeof(out[0]));
    memcpy(gone, s_of.gone, sizeof(s_of.gone));
    if (s_of.have) {
        for (uint8_t i = 0u; i < outbind_pin_count(s_of.keyed.board); ++i) {
            const int k = rxp_cell_channel(&s_of.keyed, i);
            const uint8_t g = outbind_pins(s_of.keyed.board)[i].gpio;

            if (k >= 0 && k < (int)ENTRIES && g < GPIOS) {
                by_gpio[g] = keyed_entry((unsigned)k);
                was[g] = true;
                placed[k] = true;
            }
        }
    }
    for (uint8_t i = 0u; i < outbind_pin_count(b->board); ++i) {
        const int k = rxp_cell_channel(b, i);
        const uint8_t g = outbind_pins(b->board)[i].gpio;

        if (k < 0 || k >= (int)ENTRIES || g >= GPIOS) {
            continue;
        }
        if (!s_of.have) {
            /* The first binding since the start: the map was kept for it. */
            out[k] = keyed_entry((unsigned)k);
            placed[k] = true;
        } else if (was[g]) {
            out[k] = by_gpio[g];
        } else if (read) {
            out[k] = gone[g];       /* the edit that took it was not taken */
        }
        by_gpio[g] = 0u;
        gone[g] = 0u;
    }
    for (unsigned k = 0u; k < ENTRIES; ++k) {
        dropped += keyed_entry(k) != 0u && !placed[k] ? 1u : 0u;
    }
    for (unsigned g = 0u; g < GPIOS; ++g) {
        if (by_gpio[g] != 0u) {
            gone[g] = by_gpio[g];
            ++dropped;
        }
    }
    if (read) {
        memset(gone, 0, sizeof(s_of.gone));
    }
    return dropped;
}

unsigned rxp_map_rekey(const outbind_t *b, bool read)
{
    uint16_t map[ENTRIES], gone[GPIOS];

    if (b == NULL || b->board == 0u) {
        return 0u;
    }
    /* Until the IOmcu's reading of this binding is followed, the control
     * task neither writes the map nor arms on it. */
    s_of.number = 0u;
    rx_pass_map_of_post(0u);
    const unsigned dropped = carried(b, read, map, gone);

    for (unsigned k = 0u; k < ENTRIES; ++k) {
        s_of.held[k] = keyed_entry(k);
    }
    s_of.waits = false;
    for (unsigned k = 0u; k < ENTRIES; ++k) {
        if (map[k] != rxp_map_get(k) && !store(k, map[k])) {
            /* The settings are held while the bench is ARMED, all of them:
             * the map stays with the binding it is of until SAFE. */
            s_of.next = *b;
            s_of.next_read = read;
            s_of.waits = true;
            return 0u;
        }
    }
    if (!s_of.have || s_of.keyed.board != b->board
        || memcmp(s_of.keyed.pins, b->pins, sizeof(b->pins)) != 0) {
        rx_pick_close();            /* its channel can be another output's */
    }
    s_of.keyed = *b;
    s_of.have = true;
    memcpy(s_of.gone, gone, sizeof(s_of.gone));
    if (dropped != 0u) {
        /* No output by name: the binding that had it is gone. */
        ui_router_set_alert(TR(RXP_PRUNED));
    }
    return dropped;
}

void rxp_map_confirm(uint32_t number)
{
    s_of.number = number;
    if (!s_of.waits) {
        rx_pass_map_of_post(number);
    }
}

void rxp_map_reset(void)
{
    memset(&s_of, 0, sizeof(s_of));
    rx_pass_map_of_post(0u);
}

void rxp_out_name(unsigned k, char *buf, size_t cap)
{
    const outbind_t *b = outputs_screen_binding();

    if (buf == NULL || cap == 0u) {
        return;
    }
    if (b != NULL && b->board != 0u
        && outputs_screen_read_state() == BIND_READ_OK) {
        const uint8_t n = outbind_pin_count(b->board);

        for (uint8_t i = 0u; i < n; ++i) {
            if (rxp_cell_channel(b, i) == (int)k) {
                const outbind_pin_t *pin = &outbind_pins(b->board)[i];

                if (!port_name_place(b->board, pin->gpio, buf, cap)) {
                    (void)ui_pin_name(buf, cap, pin->gpio);
                }
                return;
            }
        }
    }
    (void)snprintf(buf, cap, "OUT%02u", (k + 1u) % 100u);
}

/**
 * @brief Where each output channel stands among the board's output
 *        positions, by the binding read.
 * @param ranks Takes port_order_cell()'s place of the channel's output;
 *        PORT_ORDER_NONE for a channel on none, on a module, and while no
 *        binding is read.
 */
static void ranks_read(uint8_t ranks[ENTRIES])
{
    const outbind_t *b = outputs_screen_binding();

    memset(ranks, PORT_ORDER_NONE, ENTRIES);
    if (b == NULL || outbind_roles(b->board) == NULL
        || outputs_screen_read_state() != BIND_READ_OK) {
        return;
    }
    for (uint8_t p = 0u; p < outbind_cell_count(b->board); ++p) {
        const int k = rxp_cell_channel(b, port_order_cell(b->board, p));

        if (k >= 0 && (unsigned)k < ENTRIES) {
            ranks[k] = p;
        }
    }
}

/**
 * @brief The pulse the IOmcu drives on output @p k, for a LIVE pass-through
 *        ARMED from RECEIVER whose output carries a value.
 * @param k  The channel, 0 to 15.
 * @param ch The receiver channel the IOmcu maps to it, 1 to 16.
 * @return   The pulse, us; 0 when the panel cannot tell it.
 */
static uint16_t driven_us(unsigned k, unsigned ch)
{
    if ((s_feed.map_diff & (1u << k)) != 0u || s_feed.max_us[k] == 0u
        || s_line_bus != s_feed.bus || ch > s_line_n || s_feed.scale_old) {
        return 0u;
    }
    return out_pulse_of(rx_pass_command(s_line_us[ch - 1u],
                                        (s_feed.map[k] & LINK_RP_MAP_REVERSE)
                                            != 0u),
                        s_feed.min_us[k], s_feed.max_us[k]);
}

/**
 * @brief What a row shows: rxp_rows()'s table.
 * @param r The row; its out and rx are set.
 */
static void row_value(rxp_row_t *r)
{
    r->us = 0u;
    r->word = "--";
    if (!s_feed.known) {
        return;
    }
    if (!s_feed.enabled || s_feed.state != (uint8_t)LINK_RXP_LIVE) {
        r->word = rxp_state_text(s_feed.enabled ? s_feed.state
                                                : (unsigned)LINK_RXP_OFF);
        return;
    }
    if (!s_feed.want_on || (s_feed.pulsing & (1u << r->out)) == 0u) {
        return;
    }
    if (!s_feed.armed) {
        r->word = "SAFE";
    } else if (s_feed.armed_own) {
        r->us = driven_us(r->out, r->rx);
    }
}

unsigned rxp_rows(rxp_row_t rows[16])
{
    uint8_t ranks[ENTRIES];
    unsigned n = 0u;

    if (rows == NULL) {
        return 0u;
    }
    ranks_read(ranks);
    for (unsigned k = 0u; k < ENTRIES; ++k) {
        const uint16_t e = rxp_map_get(k);
        const unsigned ch = e & LINK_RP_MAP_CH;

        if (ch == 0u) {
            continue;
        }
        /* Before the rows whose output stands further along. */
        unsigned at = n;
        while (at > 0u && ranks[rows[at - 1u].out] > ranks[k]) {
            rows[at] = rows[at - 1u];
            --at;
        }
        rows[at].out = (uint8_t)k;
        rows[at].rx = (uint8_t)ch;
        rows[at].reverse = (e & LINK_RP_MAP_REVERSE) != 0u;
        row_value(&rows[at]);
        ++n;
    }
    return n;
}

void rxp_ui_feed(const rx_pass_feed_t *f)
{
    if (f == NULL) {
        memset(&s_feed, 0, sizeof(s_feed));
    } else {
        s_feed = *f;
    }
    if (s_of.waits && rxp_ui_editable()) {
        /* SAFE again: the map follows the binding that came meanwhile. */
        const outbind_t b = s_of.next;
        const uint32_t number = s_of.number;

        (void)rxp_map_rekey(&b, s_of.next_read);
        if (number != 0u) {
            rxp_map_confirm(number);
        }
    }
}

void rxp_ui_line(const rx_link_feed_t *f, uint32_t now_ms)
{
    s_line_n = 0u;
    if (f == NULL || f->status != (uint8_t)RX_LINK_S_RUN || !f->have
        || f->silent || f->bus != f->open_bus || f->frame.failsafe
        || f->frame.frame_lost
        || (uint32_t)(now_ms - f->now_ms)
               >= rxbus_silent_ms((rxbus_id_t)f->open_bus)) {
        return;
    }
    s_line_bus = f->open_bus;
    s_line_n = f->frame.n;
    memcpy(s_line_us, f->frame.us, sizeof(s_line_us));
}

const rx_pass_feed_t *rxp_ui_state(void)
{
    return &s_feed;
}

bool rxp_ui_active(void)
{
    return s_feed.enabled
           && (s_feed.state == (uint8_t)LINK_RXP_LIVE
               || s_feed.state == (uint8_t)LINK_RXP_HOLD);
}

bool rxp_ui_editable(void)
{
    return !s_feed.armed;
}

const char *rxp_map_locked(void)
{
    if (!rxp_ui_editable()) {
        return TR(RXP_PICK_LOCKED);
    }
    return analyser_pass_arming() ? TR(RXP_PICK_ARMING) : NULL;
}

const char *rxp_servo_refusal(void)
{
    static char text[100];
    char name[8];

    if (!s_feed.enabled || s_feed.fed == 0u) {
        /* Not known to be off is not off: SERVO waits for a read. */
        return (s_feed.unconfirmed || s_feed.fed_may != 0u)
                   ? TR(RXP_SERVO_UNCONFIRMED) : NULL;
    }
    for (unsigned k = 0u; k < ENTRIES; ++k) {
        if ((s_feed.fed & (1u << k)) != 0u) {
            rxp_out_name(k, name, sizeof(name));
            (void)snprintf(text, sizeof(text), TR(RXP_SERVO_FED), name);
            return text;
        }
    }
    return NULL;
}

const char *rxp_state_text(unsigned state)
{
    switch (state) {
    case LINK_RXP_WAIT:     return TR(RXP_ST_WAIT);
    case LINK_RXP_LIVE:     return TR(RXP_ST_LIVE);
    case LINK_RXP_HOLD:     return TR(RXP_ST_HOLD);
    case LINK_RXP_FAILSAFE: return TR(RXP_ST_FAILSAFE);
    case LINK_RXP_SILENT:   return TR(RXP_ST_SILENT);
    default:                return TR(RXP_ST_OFF);
    }
}

bool rxp_reason_text(const rx_pass_feed_t *f, char *buf, size_t cap)
{
    const char *t = NULL;

    if (f == NULL || buf == NULL || cap == 0u) {
        return false;
    }
    if (!f->up) {
        t = TR(RXP_WHY_DOWN);
    } else if (!f->has_page) {
        t = TR(RXP_WHY_NO_PAGE);
    } else if (f->want_on && !f->enabled) {
        t = TR(RXP_WHY_OPENING);
    } else if (f->enabled && (f->flags & LINK_RP_F_DROPPED) != 0u) {
        t = TR(RXP_WHY_DROPPED);
    } else if (f->enabled && (f->flags & LINK_RP_F_MISSING) != 0u) {
        t = TR(RXP_WHY_MISSING);
    } else if (f->enabled && f->scale_old) {
        t = TR(RXP_WHY_SCALE_OLD);
    } else if (f->enabled) {
        t = NULL;
    } else {
        switch ((rxp_reason_t)f->reason) {
        case RXP_R_LINE:    t = TR(RXP_WHY_LINE); break;
        case RXP_R_ARMED:   t = TR(RXP_WHY_ARMED); break;
        case RXP_R_REFUSED: t = TR(RXP_WHY_REFUSED); break;
        case RXP_R_MAP:     t = TR(RXP_WHY_MAP); break;
        case RXP_R_CUT:     t = TR(RXP_WHY_CUT); break;
        case RXP_R_STOP:    t = TR(RXP_WHY_STOP); break;
        case RXP_R_LINK:    t = TR(RXP_WHY_LINK); break;
        case RXP_R_SCALE:   t = TR(RXP_WHY_SCALE); break;
        case RXP_R_BUS:     t = TR(RXP_WHY_BUS); break;
        case RXP_R_NO_PAGE: t = TR(RXP_WHY_NO_PAGE); break;
        case RXP_R_PPM_OLD: t = TR(RXP_WHY_PPM_OLD); break;
        case RXP_R_CRSF_OLD: t = TR(RXP_WHY_CRSF_OLD); break;
        case RXP_R_NO_BUS:  t = TR(RXP_WHY_NO_BUS); break;
        case RXP_R_CLEAR:   t = TR(RXP_WHY_CLEAR); break;
        default:            t = f->scale_old ? TR(RXP_WHY_SCALE_OLD)
                                             : TR(RXP_WHY_IDLE);
                            break;
        }
    }
    (void)snprintf(buf, cap, "%s", t != NULL ? t : "");
    return t != NULL;
}
