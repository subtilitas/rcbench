/**
 * @file
 * @brief The receiver pass-through on the screens: the map the user edits, kept
 *        in the settings; what the control task reports of the pass-through;
 *        and the names the screens give an output.
 *
 * The map has one entry for each of the bank's channels 1 to 16, as the
 * RX_PASS page's MAP register (docs/LinkRx.md): receiver channel 1 to 16 in
 * bits 0 to 7, reverse in bit 8, 0 for the bench.  An entry belongs to the GPIO
 * of its output: when the binding changes, it moves to the channel the output
 * then has (rxp_map_rekey()).  The settings keep it twice: rxp_out0 to
 * rxp_out15 by output, an entry and its GPIO in one value, and rxp_map0 to
 * rxp_map15 by the bank channels of the binding, as an older image reads
 * them.  The outputs' entries are the map's word, unless there are none or
 * the sums around the channels say that an older image changed those since.
 * The channels are posted to the control task (rx_pass_map_post()) at every
 * change and at the start.  The pass-through itself is not kept: it starts
 * OFF.
 *
 * RECEIVER's MAPPING tab and the OUTPUTS grid edit the map through rx_pick.h; the
 * RECEIVER screen lists it and holds the master switch; the band shows a chip while the
 * pass-through carries pulses.  UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PASS_MAP_H
#define RCBENCH_RX_PASS_MAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "out_bind.h"
#include "settings.h"
#include "rx_pass_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bank channels the screens map: the first OUTPUTS page's 8. */
#define RXP_UI_CHANNELS 8u

/**
 * @brief Bank channel @p k's entry.
 * @param k The channel, 0 to 15.
 * @return LINK_RP_MAP_CH and LINK_RP_MAP_REVERSE bits; 0 for a channel past
 *         the map.
 */
uint16_t rxp_map_get(unsigned k);

/**
 * @brief Sets bank channel @p k's entry: kept in the settings and posted to
 *        the control task.
 * @param k     The channel, 0 to 15; others are ignored.
 * @param entry The entry; bits outside LINK_RP_MAP_CH and LINK_RP_MAP_REVERSE
 *              and a receiver channel past 16 are refused, and nothing
 *              changes.
 * @return true when the entry is the channel's now.
 */
bool rxp_map_set(unsigned k, uint16_t entry);

/**
 * @brief Bumped by every change of the map; the screens that draw it repaint
 *        on a change.
 * @return The count.
 */
uint32_t rxp_map_revision(void);

/** @brief Posts the kept map to the control task: at the start. */
void rxp_map_publish(void);

/**
 * @brief The settings observer's part: a change of any receiver-map setting,
 *        by LOAD SETTINGS, a discard, a reset or a start, takes the map's
 *        number back from the control task (rx_pass_map_of_post()) and posts
 *        that entry; the next rxp_ui_feed() lays the map out for the binding
 *        read and confirms it.  The settings are held while the bench is
 *        ARMED (settings_safe_only()), so no path moves the map then.
 * @param id The setting that changed; others are ignored.
 */
void rxp_map_settings_changed(setting_id_t id);

/**
 * @brief The bank channel a pin of a binding carries, when it is a PWM
 *        output of one channel in the first OUTPUTS page.
 * @param b     The binding.
 * @param index The pin's catalogue entry.
 * @return The channel, 0 to RXP_UI_CHANNELS - 1; -1 for a pin that is not
 *         driven as a PWM output.
 */
int rxp_cell_channel(const outbind_t *b, uint8_t index);

/**
 * @brief The map follows a change of the outputs' binding: an entry belongs to
 *        the GPIO of its output, and the channels are counted anew.
 *
 * Every output that stays a servo's PWM keeps its receiver channel and its
 * reverse at the channel it has now; the settings hold the result.  The entry
 * of an output that is none any more leaves the map, and the band says so.
 * A newly bound output has none.  An entry an edit took out comes back when
 * the reading after it still has the output: the IOmcu did not take the edit,
 * and the band's message goes.
 *
 * The first binding after a start can be any: the outputs' entries hold their
 * GPIOs.  Channels alone, of an older image, are taken as that binding's, and
 * an entry of a channel no servo is on leaves.
 *
 * Until rxp_map_confirm() the control task writes no map and arms no
 * pass-through (rx_pass_link_take()).  On an ARMED bench the settings are
 * held: the map follows once the bench is SAFE (rxp_ui_feed()).
 *
 * Called with every edit of the binding before it goes out, and with every
 * reading.
 * @param b    The binding as it stands; NULL or no board changes nothing.
 * @param read true for the IOmcu's reading, false for a screen's edit.
 * @return The entries taken out.
 */
unsigned rxp_map_rekey(const outbind_t *b, bool read);

/**
 * @brief The map follows the reading of this number: the control task may
 *        write it and arm on it.  outputs_screen_set_reading() calls it with
 *        a reading that named a binding.  A map held by an ARMED bench is
 *        confirmed at SAFE (rxp_ui_feed()).
 * @param number rx_pass_link_rebound()'s number of the reading; 0 confirms
 *               none.
 */
void rxp_map_confirm(uint32_t number);

/** @brief Forgets which binding the map is of, as at a start; for tests. */
void rxp_map_reset(void);

/**
 * @brief The name the screens give bank channel @p k's output: the role name
 *        of the pin that carries it (`J2-2` on the carrier), else its GPIO
 *        (`GPIO 5`), from the binding the OUTPUTS screen has read; without
 *        one `OUT` and the channel's number, `OUT01` for channel 0.
 * @param k   The channel, 0 to 15.
 * @param buf Takes the name.
 * @param cap Its size, at least 8.
 */
void rxp_out_name(unsigned k, char *buf, size_t cap);

/** @brief A line of the list on the RECEIVER screen. */
typedef struct {
    uint8_t     out;     /**< the bank channel, 0 to 15                    */
    uint8_t     rx;      /**< the receiver channel, 1 to 16                */
    bool        reverse; /**< the entry reverses it                        */
    uint16_t    us;      /**< the pulse the IOmcu drives on the output, us;
                              0 while it drives none or the panel cannot
                              tell which                                   */
    const char *word;    /**< what the list shows for us 0                 */
} rxp_row_t;

/**
 * @brief The mapped outputs, in channel order, each with the pulse the IOmcu
 *        drives on it or the word that says why there is none.
 *
 * The state is the IOmcu's, from its last status read; the value is computed
 * as the IOmcu computes it, from the newest frame the panel decoded of the same
 * line: rx_pass_command() clamps and reverses, out_pulse_of() scales over the
 * output's endpoints.
 *
 * | The IOmcu reports | Shown |
 * |---|---|
 * | nothing: the link is down, no page, or no status read yet | `--` |
 * | ENABLE 0 (off, asked and not on yet, stopped, cut) | OFF |
 * | WAIT, HOLD, FAILSAFE, SILENT | the state's word |
 * | LIVE, and an OFF is owed | `--` |
 * | LIVE, and the output carries no value (PULSING clear) | `--` |
 * | LIVE, and the bench is SAFE | SAFE |
 * | LIVE, and the bench is ARMED for another owner | `--` |
 * | LIVE, ARMED from RECEIVER | the pulse; `--` while the panel has no good frame of the bus the IOmcu decodes, while its map differs from the IOmcu's for that output, while the output's endpoints are not read, while the IOmcu decodes another S.BUS scale (scale_old), or once the snapshot is older than the bus's silence timeout |
 *
 * HOLD shows its word and no width: the IOmcu holds the last good frame's
 * value, and the panel's newest frame can be another one.
 * The rows stand in the order of the outputs' positions on a board with
 * connectors (port_order.h), else by channel.
 * @param rows Takes up to 16.
 * @return How many.
 */
unsigned rxp_rows(rxp_row_t rows[16]);

/**
 * @brief Takes the control task's report.
 * @param f The feed, or NULL for none: the link is down.
 */
void rxp_ui_feed(const rx_pass_feed_t *f);

/**
 * @brief Takes the receiver line's newest frame, for the pulses of
 *        rxp_rows().  Read in the same snapshot as rxp_ui_feed()'s report.
 *
 * A snapshot older than the silence timeout of the line's bus gives no pulse:
 * the control task publishes at the end of a pass, and an exchange a lost link
 * leaves unanswered holds that pass for up to 1000ms.
 * @param f      The feed, or NULL for none.
 * @param now_ms The clock f->now_ms was read from, ms.
 */
void rxp_ui_line(const rx_link_feed_t *f, uint32_t now_ms);

/**
 * @brief The report as last taken.
 * @return The feed; all zero before the first.
 */
const rx_pass_feed_t *rxp_ui_state(void);

/**
 * @brief Whether the pass-through carries pulses to outputs: ENABLE reads 1
 *        and the state is LIVE or HOLD.  The band's chip.
 * @return true while it does.
 */
bool rxp_ui_active(void);

/**
 * @brief Whether ENABLE 1 can be asked now: the bench is not ARMED.
 * @return true while it is not.
 */
bool rxp_ui_editable(void);

/**
 * @brief Why the map takes no change from the screens now: the bench is
 *        ARMED, an ARM of the RECEIVER screen is on its way
 *        (analyser_pass_arming()), or an edit of the binding or a load of the
 *        settings waits for its reading.  An entry whose output stops being a
 *        servo's PWM still leaves the map on a SAFE bench
 *        (rxp_map_rekey()).
 * @return The text; NULL while it takes one.
 */
const char *rxp_map_locked(void);

/**
 * @brief Why SERVO cannot drive the outputs: a channel of the bench's outputs
 *        is fed by the receiver pass-through.
 *
 * Applies to every target. Arming is per role and bank-wide: an ARM of the
 * surface role arms every surface output, the fed ones included, whatever
 * output the SERVO screen means to drive. So while the pass-through is
 * enabled with a mapped output, no SERVO ARM of any target is accepted; the
 * surface role is armed from the RECEIVER screen's ARM.
 *
 * @return The text, naming the first fed output, valid until the next call;
 *         NULL when no output is fed.
 */
const char *rxp_servo_refusal(void);

/**
 * @brief The state's word for the RECEIVER screen: WAIT, LIVE, HOLD,
 *        FAILSAFE or SILENT in the language in force; OFF when not enabled.
 * @param state A link_rxp_state_t.
 * @return The word.
 */
const char *rxp_state_text(unsigned state);

/**
 * @brief The reason line under the master switch.
 * @param f   The feed.
 * @param buf Takes the line.
 * @param cap Its size.
 * @return true when there is a line.
 */
bool rxp_reason_text(const rx_pass_feed_t *f, char *buf, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_PASS_MAP_H */
