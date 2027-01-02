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

/** @brief This module writes the settings itself: rxp_map_settings_changed()
 *         has nothing to do. */
static bool s_writing;

/**
 * @brief Sets a setting of the map and asks for a save when it moved.
 * @param id The setting.
 * @param v  What it is to hold, inside its row's range.
 * @return true when the setting has it; false while it is held (ARMED).
 */
static bool put(setting_id_t id, int v)
{
    if (settings_get_int(id) == v) {
        return true;
    }
    if (!rxp_ui_editable()) {
        return false;
    }
    s_writing = true;
    settings_set(id, (float)v);
    s_writing = false;
    if (settings_get_int(id) != v) {
        return false;
    }
    settings_request_save();
    ++s_map_rev;
    return true;
}

/**
 * @brief Keeps and posts the entry of a bank channel.
 * @param k     The channel.
 * @param entry The entry.
 * @return true when it is the channel's now.
 */
static bool channel_put(unsigned k, uint16_t entry)
{
    if (!put((setting_id_t)((unsigned)SET_RXP_MAP0 + k), (int)entry)) {
        return false;
    }
    rx_pass_map_set(k, entry);
    return true;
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

/** @brief Bits of an output's entry under its GPIO (SET_RXP_OUT0). */
#define OUT_SHIFT 9
/** @brief The largest GPIO an output's entry can name. */
#define OUT_GPIO_MAX 63u

/** @brief The type of s_of. */
typedef struct {
    outbind_t keyed;   /**< the binding whose channels rxp_map<n> counts       */
    bool      have;    /**< there is one: a binding was read since the start   */
    bool      loaded;  /**< the settings changed from outside this module      */
    bool      edited;  /**< `keyed` is an edit no reading has answered         */
    uint64_t  cut;     /**< bit GPIO: an edit took the output, its entry waits
                            for the reading                                    */
    outbind_t next;    /**< a binding that came while the map was held         */
    bool      waits;   /**< there is one                                       */
    bool      next_read; /**< and it is a reading                              */
    uint32_t  number;  /**< the reading the map follows; 0 after an edit       */
} map_of_t;

/** @brief Which outputs the kept map is of. */
static map_of_t s_of;

/**
 * @brief What an output's place holds.
 * @param i    The place, 0 to ENTRIES - 1.
 * @param gpio Receives the output's GPIO.
 * @return Its entry; 0 for an empty place and for a value that is none.
 */
static uint16_t out_get(unsigned i, uint8_t *gpio)
{
    const unsigned v = (unsigned)settings_get_int(
        (setting_id_t)((unsigned)SET_RXP_OUT0 + i));
    const uint16_t e = (uint16_t)(v & ENTRY_MASK);

    *gpio = (uint8_t)((v >> OUT_SHIFT) & OUT_GPIO_MAX);
    return entry_ok(e) ? e : 0u;
}

/**
 * @brief Writes an output's place.
 * @param i     The place.
 * @param gpio  The output's GPIO.
 * @param entry Its entry; 0 empties the place.
 * @return true when the setting has it.
 */
static bool out_put(unsigned i, uint8_t gpio, uint16_t entry)
{
    return put((setting_id_t)((unsigned)SET_RXP_OUT0 + i),
               entry == 0u ? 0 : (int)(((unsigned)gpio << OUT_SHIFT) | entry));
}

/**
 * @brief The entry of the output on a GPIO.
 * @param gpio The GPIO.
 * @param at   Receives its place, or a free one; ENTRIES for neither.
 * @return The entry, 0 for none.
 */
static uint16_t out_find(uint8_t gpio, unsigned *at)
{
    unsigned room = ENTRIES;

    for (unsigned i = 0u; i < ENTRIES; ++i) {
        uint8_t g = 0u;
        const uint16_t e = out_get(i, &g);

        if (e != 0u && g == gpio) {
            *at = i;
            return e;
        }
        room = e == 0u && room == ENTRIES ? i : room;
    }
    *at = room;
    return 0u;
}

/** @brief Bits of a kept sum under its phase (sum_kept()). */
#define SUM_MASK 0xFFFF

/**
 * @brief The sum of the channels' entries: an image that does not know the
 *        outputs' entries changes the channels and leaves it.
 * @param map ENTRIES entries.
 * @return 1 to 65535
 */
static int channels_sum(const int map[ENTRIES])
{
    uint32_t h = 2166136261u;

    for (unsigned k = 0u; k < ENTRIES; ++k) {
        h = (h ^ (uint32_t)map[k]) * 16777619u;
    }
    h = (h ^ (h >> 16)) & (uint32_t)SUM_MASK;
    return h != 0u ? (int)h : 1;
}

/**
 * @brief Whether the outputs' entries are the map's word, or the channels'.
 *
 * The channels are for one without entries by output, an older image's or its
 * file's, and for one whose channels an older image changed since.  A save
 * writes the first sum, the outputs, the channels and the last sum in this
 * order: two sums that differ are a save the power cut, and each output's
 * entry is whole then, while the channels can be a mix of two bindings.
 * @return true for the outputs' entries.
 */
static bool by_outputs(void)
{
    const int first = settings_get_int(SET_RXP_SUM);
    const int last = settings_get_int(SET_RXP_SUM_END);
    int map[ENTRIES];

    for (unsigned k = 0u; k < ENTRIES; ++k) {
        map[k] = settings_get_int((setting_id_t)((unsigned)SET_RXP_MAP0 + k));
    }
    return last != 0 && (first != last || (first & SUM_MASK) == channels_sum(map));
}

/**
 * @brief The GPIO of the output on a bank channel of a binding.
 * @param b The binding.
 * @param k The channel.
 * @return The GPIO; -1 for a channel that is no servo's PWM.
 */
static int channel_gpio(const outbind_t *b, unsigned k)
{
    for (uint8_t i = 0u; i < outbind_pin_count(b->board); ++i) {
        if (rxp_cell_channel(b, i) == (int)k) {
            return (int)outbind_pins(b->board)[i].gpio;
        }
    }
    return -1;
}

/**
 * @brief The outputs of a binding that take an entry.
 * @param b The binding.
 * @return Bit GPIO for each servo's PWM.
 */
static uint64_t servos_of(const outbind_t *b)
{
    uint64_t m = 0u;

    for (unsigned k = 0u; k < RXP_UI_CHANNELS; ++k) {
        const int g = channel_gpio(b, k);

        m |= g >= 0 && g <= (int)OUT_GPIO_MAX ? (uint64_t)1u << (unsigned)g
                                              : 0u;
    }
    return m;
}

/**
 * @brief The sum to keep: the channels' and a phase bit, the opposite of the
 *        one the flash has behind the channels.
 *
 * The first sum of a save so differs from the last one in the flash until the
 * save has written that too, whatever a save cut before it left there.
 * @param map ENTRIES entries.
 * @return The value of both sums.
 */
static int sum_kept(const int map[ENTRIES])
{
    const int flash = (int)settings_stored(SET_RXP_SUM_END);

    return channels_sum(map) | ((flash ^ (SUM_MASK + 1)) & (SUM_MASK + 1));
}

/**
 * @brief Whether the settings and the flash hold these channels and their
 *        sums already, and no save is on its way.
 * @param map ENTRIES entries.
 * @return true then: there is nothing to write.
 */
static bool channels_stand(const int map[ENTRIES])
{
    const int first = settings_get_int(SET_RXP_SUM);

    for (unsigned k = 0u; k < ENTRIES; ++k) {
        if (settings_get_int((setting_id_t)((unsigned)SET_RXP_MAP0 + k))
            != map[k]) {
            return false;
        }
    }
    for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
        if (settings_differs((setting_id_t)i)) {
            return false;
        }
    }
    return !settings_save_asked()
           && first == settings_get_int(SET_RXP_SUM_END)
           && (first & SUM_MASK) == channels_sum(map);
}

/**
 * @brief Writes the channels, by the outputs' entries, between their sums.
 * @param b The binding that counts them.
 * @return true when the settings hold them.
 */
static bool channels_lay(const outbind_t *b)
{
    int map[ENTRIES] = { 0 };
    bool any = settings_get_int(SET_RXP_SUM_END) != 0;
    unsigned at;

    for (unsigned k = 0u; k < RXP_UI_CHANNELS; ++k) {
        const int g = channel_gpio(b, k);

        map[k] = g >= 0 ? (int)out_find((uint8_t)g, &at) : 0;
        any = any || map[k] != 0;
    }
    /* A panel that never mapped an output keeps no sum. */
    const int sum = any ? sum_kept(map) : 0;

    if (any && channels_stand(map)) {
        return true;
    }
    if (!put(SET_RXP_SUM, sum)) {
        return false;
    }
    for (unsigned k = 0u; k < ENTRIES; ++k) {
        if (!channel_put(k, (uint16_t)map[k])) {
            return false;
        }
    }
    return put(SET_RXP_SUM_END, sum);
}

/**
 * @brief Makes the outputs' entries the map's word: from the channels when
 *        those are, and without an output that stands there twice.
 * @param b       The binding that counts the channels.
 * @param dropped Counts the entries that go.
 * @return true when the settings hold them.
 */
static bool outputs_take(const outbind_t *b, unsigned *dropped)
{
    uint16_t entry[ENTRIES] = { 0u };
    uint8_t gpio[ENTRIES] = { 0u };
    const bool own = by_outputs();

    for (unsigned i = 0u; i < ENTRIES; ++i) {
        const uint16_t e = rxp_map_get(i);
        const int g = e != 0u ? channel_gpio(b, i) : -1;

        if (own) {
            entry[i] = out_get(i, &gpio[i]);
        } else if (g >= 0) {
            entry[i] = e;
            gpio[i] = (uint8_t)g;
        } else if (e != 0u) {
            ++*dropped;             /* a channel no servo is on */
        }
    }
    for (unsigned i = 0u; i < ENTRIES; ++i) {
        bool differ = false;

        /* The places of one output with the same entry are one; with two that
         * differ among them there is none. */
        for (unsigned j = i + 1u; j < ENTRIES && entry[i] != 0u; ++j) {
            differ = differ || (entry[j] != 0u && gpio[j] == gpio[i]
                                && entry[j] != entry[i]);
        }
        for (unsigned j = i + 1u; j < ENTRIES && entry[i] != 0u; ++j) {
            entry[j] = gpio[j] == gpio[i] ? 0u : entry[j];
        }
        *dropped += differ ? 1u : 0u;
        entry[i] = differ ? 0u : entry[i];
    }
    for (unsigned i = 0u; i < ENTRIES; ++i) {
        if (!out_put(i, gpio[i], entry[i])) {
            return false;
        }
    }
    return true;
}

/**
 * @brief The outputs' entries follow a binding: one that is no servo's PWM
 *        any more leaves, at once with a reading and with the reading after
 *        it for an edit; one an edit binds has none.
 * @param now     The binding's servos, servos_of().
 * @param read    It is a reading.
 * @param cut     The outputs edits took out; moves with the call.
 * @param dropped Counts the entries that go.
 * @return true when the settings hold it.
 */
static bool outputs_follow(uint64_t now, bool read, uint64_t *cut,
                           unsigned *dropped)
{
    const uint64_t was = s_of.have ? servos_of(&s_of.keyed) : now;

    for (unsigned i = 0u; i < ENTRIES; ++i) {
        uint8_t g = 0u;
        const uint16_t e = out_get(i, &g);
        const uint64_t bit = (uint64_t)1u << g;
        const bool there = (now & bit) != 0u;

        if (e == 0u || (there && (read || (was & bit) != 0u))) {
            continue;       /* it stays */
        }
        *dropped += !there && (*cut & bit) == 0u ? 1u : 0u;
        if (!there && !read) {
            *cut |= bit;    /* it leaves with the reading */
            continue;
        }
        if (!out_put(i, g, 0u)) {
            return false;
        }
        *cut &= ~bit;
    }
    return true;
}

unsigned rxp_map_rekey(const outbind_t *b, bool read)
{
    unsigned dropped = 0u;

    if (b == NULL || b->board == 0u) {
        return 0u;
    }
    /* Until the IOmcu's reading of this binding is followed, the control
     * task neither writes the map nor arms on it. */
    s_of.number = 0u;
    rx_pass_map_of_post(0u);
    const uint64_t now = servos_of(b);
    const uint64_t cut_before = s_of.cut;
    uint64_t cut = s_of.cut;
    const outbind_t from = s_of.have ? s_of.keyed : *b;

    const bool done = outputs_take(&from, &dropped)
                      && outputs_follow(now, read, &cut, &dropped)
                      && channels_lay(b);
    s_of.waits = !done;
    if (!done) {
        /* The settings are held while the bench is ARMED, all of them: the
         * map follows at SAFE. */
        s_of.next = *b;
        s_of.next_read = read;
        return 0u;
    }
    if (!s_of.have || s_of.keyed.board != b->board
        || memcmp(s_of.keyed.pins, b->pins, sizeof(b->pins)) != 0) {
        rx_pick_close();            /* its channel can be another output's */
    }
    s_of.keyed = *b;
    s_of.have = true;
    s_of.loaded = false;
    s_of.edited = !read;
    s_of.cut = read ? 0u : cut;
    if (dropped != 0u) {
        /* No output by name: the binding that had it is gone. */
        ui_router_set_alert(TR(RXP_PRUNED));
    } else if (read && cut_before != 0u && (cut_before & ~now) == 0u
               && ui_router_alert() != NULL
               && strcmp(ui_router_alert(), TR(RXP_PRUNED)) == 0) {
        ui_router_set_alert(NULL);  /* the IOmcu did not take the edit */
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

bool rxp_map_set(unsigned k, uint16_t entry)
{
    if (k >= ENTRIES || !entry_ok(entry) || rxp_map_locked() != NULL) {
        return false;
    }
    const int g = s_of.have ? channel_gpio(&s_of.keyed, k) : -1;
    unsigned at = ENTRIES;

    if (g < 0) {
        /* No binding read, or no servo there: the next one read says what
         * the channel is. */
        return channel_put(k, entry);
    }
    (void)out_find((uint8_t)g, &at);
    return at < ENTRIES && out_put(at, (uint8_t)g, entry)
           && channels_lay(&s_of.keyed);
}

void rxp_map_settings_changed(setting_id_t id)
{
    if (s_writing || id < SET_RXP_SUM || id > SET_RXP_SUM_END) {
        return;
    }
    /* A start, LOAD SETTINGS, DISCARD: no binding is known to be this map's.
     * The control task leaves it until rxp_ui_feed() has laid it out. */
    rx_pass_map_of_post(0u);
    s_of.loaded = true;
    ++s_map_rev;
    if (id >= SET_RXP_MAP0 && id <= SET_RXP_MAP15) {
        const unsigned k = (unsigned)id - (unsigned)SET_RXP_MAP0;

        rx_pass_map_set(k, rxp_map_get(k));
    }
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
        r->word = TR(RXP_ROW_SAFE);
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
    if ((s_of.waits || (s_of.loaded && s_of.have && !s_of.edited))
        && rxp_ui_editable()) {
        /* SAFE again: the map follows the binding that came meanwhile.  Or
         * the settings were loaded: the binding is the one read. */
        const outbind_t b = s_of.waits ? s_of.next : s_of.keyed;
        const uint32_t number = s_of.number;

        (void)rxp_map_rekey(&b, s_of.waits ? s_of.next_read : true);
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
    /* A channel is an output's only by the binding a reading confirmed. */
    if (s_of.have && (s_of.edited || s_of.waits || s_of.loaded)) {
        return TR(RXP_MAP_UNREAD);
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
        case RXP_R_UNREAD:  t = TR(RXP_WHY_UNREAD); break;
        case RXP_R_CLEAR:   t = TR(RXP_WHY_CLEAR); break;
        default:            t = f->scale_old ? TR(RXP_WHY_SCALE_OLD)
                                             : TR(RXP_WHY_IDLE);
                            break;
        }
    }
    (void)snprintf(buf, cap, "%s", t != NULL ? t : "");
    return t != NULL;
}
