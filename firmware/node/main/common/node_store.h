/**
 * @file
 * @brief The node's own settings and their store: the name, the INA228's
 *        address setting, the shunt and the shunt both ends last agreed
 *        on, the INA228's range choice, its board's voltage factor and
 *        current direction, the language the last panel wrote, and the display node's SCREEN and LIGHT.  Pure C over a
 *        store of keyed values (NVS on the node, a fake in the host suite),
 *        under the host suite (test_node_store).
 *
 * The values and their defaults.  NAME: "" (the node is named
 * "rcbench-pwr-XXXX" then), up to RCNODE_UNAME_MAX (16) characters that
 * rcnode_uname_ok() takes.  INA228 ADDRESS: RCNODE_I228_AUTO, else a fixed
 * address 0x40 to 0x4F.  SHUNT: RCNODE_SHUNT_DEF_UOHM (200µΩ), 50 to
 * 10,000µΩ.  AGREED: the shunt when none is stored.  RANGE:
 * RCNODE_RANGE_AUTO, else FINE or COARSE (rcnode_adcrange_for()); a
 * panel's RANGE write and the node's own SETUP change it.  FACTOR and
 * direction (RCNODE_OP_FRONT): 1.000 and not reversed, the MATEK's; one
 * record holds both, so the two never tear.  LANG: English.
 * SCREEN: NST_SCREEN_VALUES.  LIGHT: NST_LIGHT_OFF.
 * A stored value that is out of range, or a name the rule refuses, reads as
 * its default; a read that fails reads as nothing stored.  The shunt, the
 * address and the factor are the exception, because every current is a wrong
 * one under a wrong shunt, another part's under a wrong address, and every
 * voltage is wrong under a wrong factor: one that cannot be read, or is out
 * of range, is NST_SHUNT_UNREAD, NST_I228_UNREAD or NST_FACTOR_UNREAD until
 * somebody writes it, and the node sends no value meanwhile (nst_unread()).
 *
 * Two writers.  The node's own SETUP (nst_setup_save()) changes the name,
 * the address, the shunt, the factor with the direction and the range choice; a changed shunt keeps AGREED and starts the
 * change's clock, so a panel that links later sees a node-side change
 * (rcnode_shunt_sync()).  A panel's write over the link (nst_panel_op())
 * changes one value; its SHUNT sets the shunt and AGREED to the value
 * written and stops the clock.  Each change is stored at once.
 *
 * SCREEN and LIGHT are the display node's own (decision D14): only
 * its SETUP writes them, every role keeps them, and no panel reads or
 * writes them.  SCREEN picks the meter's screen (NST_SCREEN_*).  LIGHT
 * picks what the LED strip on IO44 follows (NST_LIGHT_*, node_strip.h).
 * The key "turn" in the NVS namespace "node" is reserved: nodes on the
 * discontinued Waveshare ESP32-C6-Touch-LCD-1.47 hold their screen's
 * orientation there, 1 byte, 0 to 3.  No value takes that key.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ncore_store.h"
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
    NST_K_FRONT,     /**< the voltage factor in bits 0-14, NST_FRONT_REV reversed, 2 bytes */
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

/** @brief Where the values are kept. */
typedef struct {
    /** @brief Read a value.  @param ctx ctx.  @param k The key.  @param buf
     *  Receives it.  @param n Its size; a name's buffer holds 17 bytes.
     *  @return NCORE_READ_NONE when none is stored, NCORE_READ_ERROR when the
     *  read failed. */
    ncore_read_t (*load)(void *ctx, nst_key_t k, void *buf, size_t n);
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
#define NST_CH_FRONT 0x80u  /**< the voltage factor or the current direction */
/** @} */

/** @brief NST_K_FRONT's bit 15: the direction is reversed. */
#define NST_FRONT_REV 0x8000u

/** @brief nst_vals_t's shunt, i228 and factor whose stored value cannot be read.
 *  @{ */
#define NST_SHUNT_UNREAD 0u     /**< no shunt has 0uOhm */
#define NST_I228_UNREAD  0xFFu  /**< neither AUTO nor an address */
#define NST_FACTOR_UNREAD RCNODE_FACTOR_NONE /**< no factor is 0 */
/** @} */

/** @brief The values the node's SETUP edits. */
typedef struct {
    char     name[RCNODE_UNAME_MAX + 1u];  /**< the name, "" none */
    uint8_t  i228;                         /**< RCNODE_I228_AUTO, fixed or NST_I228_UNREAD */
    uint16_t shunt;                        /**< µΩ, or NST_SHUNT_UNREAD */
    uint8_t  screen;                       /**< NST_SCREEN_* */
    uint8_t  light;                        /**< NST_LIGHT_* */
    uint8_t  range;                        /**< RCNODE_RANGE_*, AUTO without a shunt */
    uint16_t factor;                       /**< the voltage factor, 0.001 steps, or NST_FACTOR_UNREAD */
    bool     reversed;                     /**< the board turns the current's sign */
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
    bool       front_asked; /**< the central on the link wrote FRONT */
    uint8_t    front_seq;  /**< the next RCNODE_T_PWR_FRONT's seq, its own count */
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
 * @brief The settings a reading needs that the store did not give.
 * @param v The values.
 * @return NST_CH_SHUNT, NST_CH_I228 and NST_CH_FRONT as they apply; 0 when a
 *         reading holds.
 */
unsigned nst_unread(const nst_vals_t *v);

/**
 * @brief The node's own SETUP saved: each value that differs is stored.
 *        A changed shunt starts the change's clock and keeps the agreed
 *        shunt.  Values out of range change nothing.  NST_SHUNT_UNREAD,
 *        NST_I228_UNREAD and NST_FACTOR_UNREAD are no choice: that value
 *        stays as it is, the direction with the factor.
 * @param s      The settings.
 * @param io     The store.
 * @param v      The values.
 * @param now_ms The node's ms clock.
 * @return NST_CH_* of what changed; 0 for nothing or a value refused.
 */
unsigned nst_setup_save(nst_t *s, const nst_io_t *io, const nst_vals_t *v,
                        uint32_t now_ms);

/**
 * @brief A panel's write over the link: NAME, I228, RANGE, FRONT or SHUNT.
 *        FRONT with a factor sets it and the direction; its read (factor
 *        RCNODE_FACTOR_NONE) changes nothing.  SHUNT sets
 *        the shunt and the agreed shunt to its value and stops the change's
 *        clock.  Another operation, and I228, RANGE, FRONT or SHUNT on a role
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
 *        t_node is left 0.  A shunt that cannot be read goes out as 0, the
 *        agreed one as well, so a panel writes its own (rcnode_shunt_sync());
 *        an address that cannot be read goes out as AUTO.
 * @param s      The settings.
 * @param now_ms The node's ms clock.
 * @param out    Receives them.  shunt_age_s is the time since the node's
 *               own change, whole seconds, up to 65,534; RCNODE_AGE_NONE
 *               without one.  The power role sets RCNODE_CF_RANGE and its
 *               range choice in the flags.
 */
void nst_config(nst_t *s, uint32_t now_ms, rcnode_config_t *out);

/**
 * @brief RCNODE_OP_FRONT on this link: RCNODE_T_PWR_FRONT goes on STREAM from
 *        here to the link's end (nst_ask()).  A central built before FRONT
 *        never writes it and never receives a packet it does not know.
 * @param s The settings; a role without a shunt answers nothing.
 */
void nst_front_ask(nst_t *s);

/**
 * @brief The voltage factor and the direction as RCNODE_T_PWR_FRONT carries
 *        them, when the central on the link asked: the header's seq is the
 *        packet's own count and t_node is left 0.
 * @param s   The settings.
 * @param out Receives them; the factor is RCNODE_FACTOR_NONE while it cannot
 *            be read.
 * @return false when none is due: @p out stays.
 */
bool nst_front(nst_t *s, rcnode_pwr_front_t *out);

#ifdef __cplusplus
}
#endif
