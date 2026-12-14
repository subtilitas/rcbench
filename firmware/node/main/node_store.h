/**
 * @file node_store.h
 * @brief The node's own settings and their store: the name, the INA228's
 *        address setting, the shunt and the shunt both ends last agreed
 *        on, the INA228's range choice, the language the last panel
 *        wrote, the display node's SCREEN and LIGHT, and the screen's
 *        TURN.  Pure C over a store
 *        of keyed values (NVS on the node, a fake in the host suite),
 *        under the host suite (test_node_store).
 *
 * The values and their defaults.  NAME: "" (the node is named
 * "rcbench-pwr-XXXX" then), up to RCNODE_UNAME_MAX (16) characters that
 * rcnode_uname_ok() takes.  INA228 ADDRESS: RCNODE_I228_AUTO, else a fixed
 * address 0x40 to 0x4F.  SHUNT: RCNODE_SHUNT_DEF_UOHM (200µΩ), 50 to
 * 10,000µΩ.  AGREED: the shunt when none is stored.  RANGE:
 * RCNODE_RANGE_AUTO, else FINE or COARSE (rcnode_adcrange_for()); a
 * panel's RANGE write and the node's own SETUP change it.  LANG: English.
 * SCREEN: NST_SCREEN_VALUES.  LIGHT: NST_LIGHT_OFF.  TURN: NST_TURN_NONE.
 * A stored value that is out of range, or a name the rule refuses, reads as
 * its default; a read that fails reads as nothing stored.
 *
 * Two writers.  The node's own SETUP (nst_setup_save()) changes the name,
 * the address, the shunt and the range choice; a changed shunt keeps AGREED and starts the
 * change's clock, so a panel that links later sees a node-side change
 * (rcnode_shunt_sync()).  A panel's write over the link (nst_panel_op())
 * changes one value; its SHUNT sets the shunt and AGREED to the value
 * written and stops the clock.  Each change is stored at once.
 *
 * SCREEN, LIGHT and TURN are the display node's own (decision D14): only
 * its SETUP writes them, every role keeps them, and no panel reads or
 * writes them.  SCREEN picks the meter's screen (NST_SCREEN_*).  LIGHT
 * picks what the LED strip on IO44 follows (NST_LIGHT_*, node_strip.h).
 * TURN picks how the Waveshare ESP32-C6-Touch-LCD-1.47's screen reads in
 * the ANGLE role (NST_TURN_*): its ANGLE SETUP alone offers it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The stored values' keys. */
typedef enum {
    NST_K_NAME = 0,  /**< the name, a string of 16 characters at most */
    NST_K_I228,      /**< the address setting, 1 byte */
    NST_K_SHUNT,     /**< the shunt, 2 bytes, µΩ */
    NST_K_AGREED,    /**< the agreed shunt, 2 bytes, µΩ */
    NST_K_LANG,      /**< RCNODE_LANG_*, 1 byte */
    NST_K_RANGE,     /**< RCNODE_RANGE_*, 1 byte */
    NST_K_SCREEN,    /**< NST_SCREEN_*, 1 byte */
    NST_K_LIGHT,     /**< NST_LIGHT_*, 1 byte */
    NST_K_TURN,      /**< NST_TURN_*, 1 byte */
    NST_K_COUNT      /**< the number of keys */
} nst_key_t;

/** @brief SCREEN: the meter's screen.  Another stored value reads as
 *  NST_SCREEN_VALUES. @{ */
#define NST_SCREEN_VALUES 0u  /**< the values screen (node_view.h), the default */
#define NST_SCREEN_GRAPH  1u  /**< the graph screen (node_gview.h) */
#define NST_SCREEN_N      2u  /**< the count */
/** @} */

/** @brief LIGHT: what the LED strip on IO44 follows (node_strip.h).
 *  Another stored value reads as NST_LIGHT_OFF. @{ */
#define NST_LIGHT_OFF   0u  /**< one all-off frame, then IO44 not driven; the default */
#define NST_LIGHT_POWER 1u  /**< colour and brightness from the power's share of the run's peak */
#define NST_LIGHT_TEMP  2u  /**< colour from the hottest TMP1075 */
#define NST_LIGHT_N     3u  /**< the count */
/** @} */

/** @brief TURN: how the screen reads, the display turned by 90° with its
 *  USB-C end at the left or at the right, or by 180° with it at the
 *  bottom (nui.h's NUI_TURN_*).  Another stored value reads as
 *  NST_TURN_NONE; firmware that knows 0 to 2 only reads a stored 3 as
 *  NST_TURN_NONE. @{ */
#define NST_TURN_NONE   0u  /**< portrait, USB-C at the top; the default */
#define NST_TURN_LEFT   1u  /**< landscape, USB-C at the left */
#define NST_TURN_RIGHT  2u  /**< landscape, USB-C at the right */
#define NST_TURN_BOTTOM 3u  /**< portrait, USB-C at the bottom */
#define NST_TURN_N      4u  /**< the count */
/** @} */

/** @brief Where the values are kept. */
typedef struct {
    /** @brief Read a value.  @param ctx ctx.  @param k The key.  @param buf
     *  Receives it.  @param n Its size; a name's buffer holds 17 bytes.
     *  @return false when none is stored or the read failed. */
    bool (*load)(void *ctx, nst_key_t k, void *buf, size_t n);
    /** @brief Store a value.  @param ctx ctx.  @param k The key.  @param buf
     *  The value.  @param n Its size; a name is its characters and a NUL.
     *  @return false when the write failed. */
    bool (*save)(void *ctx, nst_key_t k, const void *buf, size_t n);
    void *ctx;  /**< passed unchanged */
} nst_io_t;

/** @brief What a change touched. @{ */
#define NST_CH_NAME  0x01u  /**< the name */
#define NST_CH_I228  0x02u  /**< the address setting */
#define NST_CH_SHUNT 0x04u  /**< the shunt in force */
#define NST_CH_AGREE 0x08u  /**< the agreed shunt only */
#define NST_CH_RANGE 0x10u  /**< the range choice */
#define NST_CH_SCREEN 0x20u /**< SCREEN */
#define NST_CH_LIGHT 0x40u  /**< LIGHT */
#define NST_CH_TURN  0x80u  /**< TURN */
/** @} */

/** @brief The values the node's SETUP edits. */
typedef struct {
    char     name[RCNODE_UNAME_MAX + 1u];  /**< the name, "" none */
    uint8_t  i228;                         /**< RCNODE_I228_AUTO or fixed */
    uint16_t shunt;                        /**< µΩ */
    uint8_t  screen;                       /**< NST_SCREEN_* */
    uint8_t  light;                        /**< NST_LIGHT_* */
    uint8_t  turn;                         /**< NST_TURN_* */
    uint8_t  range;                        /**< RCNODE_RANGE_*, AUTO without a shunt */
} nst_vals_t;

/** @brief The node's settings.  Members are private but for the tests. */
typedef struct {
    nst_vals_t v;          /**< the values in force */
    uint16_t   agreed;     /**< the shunt both ends last agreed on, µΩ */
    uint8_t    lang;       /**< RCNODE_LANG_* the last panel wrote */
    bool       power;      /**< the role keeps a shunt and an address */
    bool       aged;       /**< the node's own SETUP changed the shunt since
                                the start, and no SHUNT write came after */
    uint32_t   changed_ms; /**< when, the node's ms clock */
    uint32_t   failed;     /**< store writes that failed */
    bool       asked;      /**< the central on the link wrote CONFIG */
    uint8_t    cfg_seq;    /**< the next CONFIG's seq, its own count */
} nst_t;

/**
 * @brief The values from the store, each checked; one out of range is its
 *        default (above).
 * @param s     The settings.
 * @param io    The store; NULL reads every value as its default.
 * @param power The power role: a shunt and an address are kept; else they
 *              read as their defaults and nothing writes them.
 */
void nst_load(nst_t *s, const nst_io_t *io, bool power);

/**
 * @brief The node's own SETUP saved: each value that differs is stored.
 *        A changed shunt starts the change's clock and keeps the agreed
 *        shunt.  Values out of range change nothing.
 * @param s      The settings.
 * @param io     The store.
 * @param v      The values.
 * @param now_ms The node's ms clock.
 * @return NST_CH_* of what changed; 0 for nothing or a value refused.
 */
unsigned nst_setup_save(nst_t *s, const nst_io_t *io, const nst_vals_t *v,
                        uint32_t now_ms);

/**
 * @brief A panel's write over the link: NAME, I228, RANGE or SHUNT.  SHUNT sets
 *        the shunt and the agreed shunt to its value and stops the change's
 *        clock.  Another operation, and I228, RANGE or SHUNT on a role
 *        without a shunt, change nothing.
 * @param s  The settings.
 * @param io The store.
 * @param c  The write, decoded (rcnode_dec_ctl()).
 * @return NST_CH_* of what changed; 0 for nothing.
 */
unsigned nst_panel_op(nst_t *s, const nst_io_t *io, const rcnode_ctl_t *c);

/**
 * @brief LANG from a panel: kept, so the node's own SETUP shows the last
 *        panel's language after a restart.
 * @param s    The settings.
 * @param io   The store.
 * @param lang RCNODE_LANG_*; another value is English.
 * @return true when it changed.
 */
bool nst_lang(nst_t *s, const nst_io_t *io, uint8_t lang);

/**
 * @brief RCNODE_OP_CONFIG on this link, or the link's end: CONFIG goes on
 *        STREAM only between the two, so a central built before CONFIG,
 *        which never writes it, never receives a packet it does not know.
 * @param s  The settings.
 * @param on true for the write, false for the link's end.
 */
void nst_ask(nst_t *s, bool on);

/**
 * @brief Whether a change goes out as CONFIG now.
 * @param s The settings.
 * @return true once the central on the link wrote CONFIG.
 */
bool nst_sends_config(const nst_t *s);

/**
 * @brief The settings as RCNODE_T_CONFIG carries them: the header's seq is
 *        CONFIG's own count, apart from STREAM's (the next one taken), and
 *        t_node is left 0.
 * @param s      The settings.
 * @param now_ms The node's ms clock.
 * @param out    Receives them.  shunt_age_s is the time since the node's
 *               own change, whole seconds, up to 65,534; RCNODE_AGE_NONE
 *               without one.  The power role sets RCNODE_CF_RANGE and its
 *               range choice in the flags.
 */
void nst_config(nst_t *s, uint32_t now_ms, rcnode_config_t *out);

#ifdef __cplusplus
}
#endif
