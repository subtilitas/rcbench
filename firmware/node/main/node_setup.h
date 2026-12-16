/**
 * @file node_setup.h
 * @brief The display node's boot splash and its own SETUP without
 *        hardware: the screens, their taps, the timers and the edits.
 *        Pure C, under the host suite (test_node_setup); drawn by
 *        node_setup_view.c (tools/render_node.py).
 *
 * The splash.  After power-on and after every restart the screen shows, for
 * NS_SPLASH_MS (10s), the product name, the node's role, its name, its
 * firmware and "JuWi made", with a SETUP button of 200 x 52px and a bar
 * of the time left.  A tap on SETUP opens SETUP; it is the only way in.
 * No tap goes to the meter (node_view.h) when the 10s end.  A panel that
 * links during the 10s changes nothing: SETUP stays on offer for the whole
 * 10s, and an open SETUP stays open while a panel or a phone connects.
 *
 * SETUP.  Three pages of up to three rows of 48px over a foot row of three
 * buttons of 96 x 48px: BACK (slot 0, always the bottom left), PAGE n+1
 * (slot 1) and SAVE (slot 2).  Page 1: NAME (the name keyboard), SCREEN
 * (VALUES or GRAPH), LIGHT (OFF, POWER or TEMPERATURE).  Page 2: INA228
 * ADDRESS (AUTO or a fixed address picked from the scan's INA228s),
 * INA228 RANGE (AUTO, FINE or COARSE, the panel's NODE RANGE), SHUNT (the
 * keypad, 50 to 10,000µΩ).  Page 3: I2C SCAN (the bus's answering
 * addresses, node_scan.h).  A choice row opens a list of its values.  The
 * rows of every page edit one copy; SAVE on any page hands it to the
 * caller (NS_ACT_SAVE), BACK on any page drops it (NS_ACT_LEAVE).  Both go
 * to the meter.  NS_IDLE_MS (60s) without a tap in SETUP is BACK.  Every
 * other screen has BACK in slot 0 as well and goes back one step.  Only
 * taps act: no hold, no swipe.
 *
 * The keyboard has two pages of keys of 32 x 48px under the field: ABC
 * (A to Z, DEL) and 123 (0 to 9, "-", "_", ".", SPACE, CLR, DEL); the foot
 * row holds BACK, the other page's name and OK.  It types the characters
 * rcnode_uname_ok() takes, 16 at most; OK drops the spaces at either end.
 * An empty name is no name.  The keypad's keys are 76 x 48px, 4 columns of
 * 3 rows, with BACK and OK in the foot row; it types up to 5 digits; OK
 * refuses a shunt outside 50 to 10,000µΩ and shows the range in the
 * warning colour.
 *
 * Texts: English, or German when the last panel linked wrote LANG German
 * (node_store.h); "JuWi made" is the same in both.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "node_scan.h"
#include "node_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Timing, ms. @{ */
#define NS_SPLASH_MS 10000u  /**< the splash, then the meter */
#define NS_IDLE_MS   60000u  /**< SETUP without a tap, then BACK */
/** @} */

/** @brief The screen shown. */
typedef enum {
    NS_SPLASH = 0,  /**< the boot splash */
    NS_METER,       /**< the meter (node_view.h) */
    NS_LIST,        /**< SETUP's page 1: NAME, SCREEN, LIGHT */
    NS_NAME,        /**< NAME's keyboard */
    NS_SCAN,        /**< I2C SCAN's result */
    NS_ADDR,        /**< INA228 ADDRESS's choice */
    NS_SHUNT,       /**< SHUNT's keypad */
    NS_LIST2,       /**< SETUP's page 2: INA228 ADDRESS, INA228 RANGE, SHUNT */
    NS_PICK,        /**< a row's choice list: SCREEN, LIGHT or INA228 RANGE */
    NS_LIST3,       /**< SETUP's page 3: I2C SCAN */
} ns_mode_t;

/** @brief The rows with a choice list, ns_t's pick. @{ */
#define NS_P2_SCREEN 0  /**< SCREEN */
#define NS_P2_LIGHT  1  /**< LIGHT */
#define NS_P2_RANGE  2  /**< INA228 RANGE: RCNODE_RANGE_*, the panel's NODE RANGE */
#define NS_P2_ROWS   3  /**< the count */
/** @} */
/** @brief The most values a choice list holds. */
#define NS_OPTS 3

/** @brief What a step asks of the caller. */
typedef enum {
    NS_ACT_NONE = 0,  /**< nothing */
    NS_ACT_SCAN,      /**< run the scan, then ns_scan_done() */
    NS_ACT_SAVE,      /**< store edit (nst_setup_save()), restart the meter */
    NS_ACT_LEAVE,     /**< back to the meter, nothing stored */
} ns_act_t;

/** @brief The targets a tap can hit; the drawing's boxes (ns_box()). */
typedef enum {
    NS_T_NONE = 0,
    NS_T_SETUP,       /**< the splash's SETUP button */
    NS_T_ROW0,        /**< SETUP's first row; the next two follow */
    NS_T_ROW2 = NS_T_ROW0 + 2,
    NS_T_LEFT,        /**< the foot row's slot 0: BACK on every screen but the splash */
    NS_T_RIGHT,       /**< the foot row's slot 2: SAVE, or AGAIN on a scan and on the address choice */
    NS_T_KEY0,        /**< a keyboard's or keypad's first key */
    NS_T_KEY_LAST = NS_T_KEY0 + 44,
    NS_T_AUTO,        /**< the address's AUTO */
    NS_T_CHIP0,       /**< the first address chip of a scan or a choice */
    NS_T_CHIP_LAST = NS_T_CHIP0 + 35,
    NS_T_PAGE,        /**< the list's slot 1: the next page */
    NS_T_OPT0,        /**< a choice list's first value */
    NS_T_OPT_LAST = NS_T_OPT0 + NS_OPTS - 1,
    NS_T_END,         /**< one past the last target */
} ns_target_t;

/** @brief The keyboard's keys after its 40 characters.  The characters
 *  are Q to P, A to L, Z to M, 0 to 9, "-", "_" and ".", then DEL. @{ */
#define NS_KB_CHARS  40                 /**< the characters and DEL */
#define NS_KB_DEL    39                 /**< the 40th: DEL */
#define NS_KB_SPACE  NS_KB_CHARS        /**< SPACE */
#define NS_KB_CLR    (NS_KB_CHARS + 1)  /**< CLR */
#define NS_KB_BACK   (NS_KB_CHARS + 2)  /**< BACK: the foot row's slot 0 */
#define NS_KB_OK     (NS_KB_CHARS + 3)  /**< OK: the foot row's slot 2 */
#define NS_KB_PAGE   (NS_KB_CHARS + 4)  /**< the other page: the foot row's slot 1 */
#define NS_KB_KEYS   (NS_KB_CHARS + 5)  /**< the count */
/** @} */

/** @brief The keypad's keys: 0 to 9, then these. @{ */
#define NS_KP_DEL    10  /**< DEL */
#define NS_KP_CLR    11  /**< CLR */
#define NS_KP_BACK   12  /**< BACK: the foot row's slot 0 */
#define NS_KP_OK     13  /**< OK */
#define NS_KP_KEYS   14  /**< the count */
/** @} */

/** @brief The most chips a scan screen shows; past it a "+N". */
#define NS_SCAN_CHIPS 30
/** @brief The most chips a page of the address choice shows: 2 rows of 6.
 *  More choices stand on further pages (PAGE n). */
#define NS_ADDR_CHIPS 12

/** @brief The splash's, and SETUP's, state. */
typedef struct {
    uint8_t    mode;         /**< ns_mode_t */
    uint8_t    from;         /**< the list page a screen under it goes back to: NS_LIST, NS_LIST2 or NS_LIST3 */
    uint8_t    kpage;        /**< the keyboard's page: 0 ABC, 1 123 */
    uint8_t    lang;         /**< RCNODE_LANG_* */
    uint8_t    fw[4];        /**< the firmware, MAJOR, MINOR, PATCH, RC
                                  (0 for a final release) */
    uint32_t   t_start;      /**< the splash's start */
    uint32_t   t_touch;      /**< SETUP's last tap */
    nst_vals_t edit;         /**< the values SETUP edits */
    nscan_t    scan;         /**< the last scan */
    char       text[RCNODE_UNAME_MAX + 1u]; /**< the keyboard's text */
    char       num[6];       /**< the keypad's digits */
    bool       refused;      /**< the keypad's OK refused the value */
    uint8_t    pick;         /**< the choice list's row, NS_P2_* */
    uint8_t    apage;        /**< the address choice's chip page, 0 first */
    uint16_t   rev;          /**< counts changes the drawing shows */
} ns_t;

/**
 * @brief The splash at power-on.
 * @param s      The state.
 * @param vals   The values in force: SETUP starts its copy from them.
 * @param lang   RCNODE_LANG_*.
 * @param fw     The firmware, 4 bytes: MAJOR, MINOR, PATCH and the release
 *               candidate's N, 0 for a final release; NULL is 0.0.0.
 * @param now_ms The node's ms clock.
 */
void ns_init(ns_t *s, const nst_vals_t *vals, uint8_t lang,
             const uint8_t fw[4], uint32_t now_ms);

/**
 * @brief Time passes: the splash ends at NS_SPLASH_MS; SETUP ends after
 *        NS_IDLE_MS without a tap.  A link changes neither.
 * @param s      The state.
 * @param now_ms The clock.
 * @return NS_ACT_LEAVE when SETUP ended; NS_ACT_NONE otherwise, the end
 *         of the splash included (mode is then NS_METER).
 */
ns_act_t ns_tick(ns_t *s, uint32_t now_ms);

/**
 * @brief A tap at screen px @p x, @p y.
 * @param s      The state.
 * @param x      Screen px.
 * @param y      Screen px.
 * @param now_ms The clock.
 * @return What the caller does.
 */
ns_act_t ns_tap(ns_t *s, int x, int y, uint32_t now_ms);

/**
 * @brief The scan the caller ran for NS_ACT_SCAN.
 * @param s The state.  @param r Its result.
 */
void ns_scan_done(ns_t *s, const nscan_t *r);

/**
 * @brief Whether SETUP is open: one of its screens shows.
 * @param s The state.
 * @return true from the SETUP tap to SAVE, BACK or the idle end.
 */
bool ns_in_setup(const ns_t *s);

/**
 * @brief The splash's time left.
 * @param s The state.  @param now_ms The clock.
 * @return ms, 0 past NS_SPLASH_MS or off the splash.
 */
uint32_t ns_splash_left(const ns_t *s, uint32_t now_ms);

/**
 * @brief The row a list's slot shows.
 * @param s    The state; the mode picks the page.
 * @param slot 0 to 2.
 * @return A row of ns_row_value(): 0 NAME, 1 I2C SCAN, 2 INA228 ADDRESS,
 *         3 SHUNT, NS_ROW_SCREEN, NS_ROW_LIGHT, NS_ROW_RANGE; -1 for no
 *         row, or when no list shows.
 */
int ns_list_row(const ns_t *s, int slot);

/**
 * @brief Whether a target takes a tap.  The scan's chips are results,
 *        not buttons.
 * @param s The state.  @param t ns_target_t.
 * @return true when a tap on the target does something.
 */
bool ns_is_control(const ns_t *s, int t);

/**
 * @brief The target under a point on the screen shown.
 * @param s The state.  @param x Screen px.  @param y Screen px.
 * @return ns_target_t; NS_T_NONE for none.
 */
int ns_hit(const ns_t *s, int x, int y);

/**
 * @brief A target's box on the screen shown.
 * @param s   The state.
 * @param t   ns_target_t.
 * @param out Receives the box.
 * @return false when the screen has no such target.
 */
bool ns_box(const ns_t *s, int t, gfx_rect_t *out);

/**
 * @brief The address chip @p i of the screen shown: the scan's answering
 *        addresses, or on the address choice the INA228s found and the
 *        fixed address in force.
 * @param s The state.  @param i The chip.
 * @return The address; 0 past the last.
 */
uint8_t ns_chip_addr(const ns_t *s, int i);

/**
 * @brief The address chips the screen shown has.
 * @param s The state.
 * @return The count on the page shown, NS_SCAN_CHIPS or NS_ADDR_CHIPS at
 *         most.
 */
int ns_chips(const ns_t *s);

/**
 * @brief The pages of the address choice's chips.
 * @param s The state.
 * @return 1 when every choice fits one page, else the pages (PAGE n shows
 *         the next, the last goes round to the first); 1 on any other screen.
 */
int ns_addr_pages(const ns_t *s);

/**
 * @brief A keyboard key's label: the character, or SPACE, CLR, CANCEL,
 *        OK, DEL in the state's language.
 * @param s The state.  @param key 0 to NS_KB_KEYS - 1.
 * @return The label; "" out of range.
 */
const char *ns_kb_label(const ns_t *s, int key);

/**
 * @brief A keypad key's label.
 * @param s The state.  @param key 0 to NS_KP_KEYS - 1.
 * @return The label; "" out of range.
 */
const char *ns_kp_label(const ns_t *s, int key);

/** @brief The texts the screens draw, by language. */
typedef enum {
    NS_TX_ROLE = 0,  /**< "POWER NODE" */
    NS_TX_FW,        /**< "FIRMWARE %u.%u.%u" */
    NS_TX_CREDIT,    /**< "JuWi made" */
    NS_TX_SETUP,     /**< "SETUP" */
    NS_TX_TITLE,     /**< "NODE SETUP" */
    NS_TX_NAME,      /**< "NAME" */
    NS_TX_SCAN,      /**< "I2C SCAN" */
    NS_TX_ADDR,      /**< "INA228 ADDRESS" */
    NS_TX_SHUNT,     /**< "SHUNT" */
    NS_TX_BACK,      /**< "BACK" */
    NS_TX_SAVE,      /**< "SAVE" */
    NS_TX_AGAIN,     /**< "AGAIN" */
    NS_TX_NONE,      /**< "NONE": no name */
    NS_TX_TAP_SCAN,  /**< "TAP TO SCAN" */
    NS_TX_FOUND,     /**< "%u FOUND" */
    NS_TX_AUTO,      /**< "AUTO" */
    NS_TX_NO_ANSWER, /**< "NO ADDRESS ANSWERS" */
    NS_TX_NO_INA,    /**< "NO INA228 FOUND" */
    NS_TX_LEGEND,    /**< "INA228" beside its colour */
    NS_TX_RANGE,     /**< "50-10000uΩ" */
    NS_TX_MORE,      /**< "+%u MORE" */
    NS_TX_PAGE1,     /**< "PAGE 1" */
    NS_TX_PAGE2,     /**< "PAGE 2" */
    NS_TX_PAGE3,     /**< "PAGE 3" */
    NS_TX_SCREEN,    /**< "SCREEN" */
    NS_TX_LIGHT,     /**< "LIGHT" */
    NS_TX_VALUES,    /**< "VALUES": SCREEN's values screen */
    NS_TX_GRAPH,     /**< "GRAPH": SCREEN's graph screen */
    NS_TX_OFF,       /**< "OFF": LIGHT off */
    NS_TX_POWER,     /**< "POWER": LIGHT follows the power */
    NS_TX_TEMP,      /**< "TEMPERATURE": LIGHT follows the temperature */
    NS_TX_LEGEND_TMP,/**< "TMP1075" beside its colour */
    NS_TX_INA_RANGE, /**< "INA228 RANGE" */
    NS_TX_FINE,      /**< "FINE": ADCRANGE 1 */
    NS_TX_COARSE,    /**< "COARSE": ADCRANGE 0 from 82uΩ */
    NS_TX_ROLE_ANGLE,/**< "ANGLE NODE": the round node's ANGLE role */
    NS_TX_PAGE_N,    /**< "PAGE %u": the round node's PAGE button */
    NS_TX_COUNT
} ns_text_t;

/**
 * @brief A text in @p lang.
 * @param lang RCNODE_LANG_*; another value is English.
 * @param t    ns_text_t.
 * @return The text; "" out of range.
 */
const char *ns_text(uint8_t lang, int t);

/**
 * @brief A row's value as SETUP's list shows it: the name or NONE, the
 *        scan's count or TAP TO SCAN, AUTO or the address, the shunt; on
 *        page 2 SCREEN's, LIGHT's and INA228 RANGE's values.
 * @param s   The state.
 * @param row 0 to 3 for page 1; NS_ROW_SCREEN, NS_ROW_LIGHT, NS_ROW_RANGE
 *            for page 2.
 * @param buf Receives the text.
 * @param n   Its size.
 */
void ns_row_value(const ns_t *s, int row, char *buf, size_t n);

/** @brief ns_row_value()'s rows of page 2. @{ */
#define NS_ROW_SCREEN 4  /**< SCREEN */
#define NS_ROW_LIGHT  5  /**< LIGHT */
#define NS_ROW_RANGE  6  /**< INA228 RANGE */
/** @} */

/**
 * @brief The values the choice list offers: 2 for SCREEN, 3 for LIGHT and
 *        for INA228 RANGE.
 * @param s The state.
 * @return The count; 0 for NULL.
 */
int ns_opts(const ns_t *s);

/**
 * @brief A choice list's value's label, the stored value's order
 *        (NST_SCREEN_*, NST_LIGHT_*, RCNODE_RANGE_*).
 * @param s The state.  @param i 0 to ns_opts() - 1.
 * @return The label; "" out of range.
 */
const char *ns_opt_label(const ns_t *s, int i);

/**
 * @brief The value in force of the choice list's row.
 * @param s The state.
 * @return NST_SCREEN_*, NST_LIGHT_* or RCNODE_RANGE_*; 0 for NULL.
 */
int ns_opt_now(const ns_t *s);

#ifdef __cplusplus
}
#endif
