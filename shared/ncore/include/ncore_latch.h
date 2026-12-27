/**
 * @file
 * @brief The power of a node board with a latch (the Waveshare
 *        ESP32-S3-Touch-LCD-1.85): the PWR key's gestures, the backlight's
 *        dimming, the auto off, the low-cell cutoff and what switching off
 *        does on the cell and on USB.  Pure C, under the host suite
 *        (test_ncore_latch); both roles of the board run it.
 *
 * Stepped every NCORE_LATCH_STEP_MS with the key's level, the touches,
 * the link and, once a second, a new cell reading:
 *
 * - The key counts only after it was seen released once since the start:
 *   it is held to switch the board on.
 * - The key's gestures are dial_button.h's: released before 1,000ms, the
 *   backlight goes off or on again (the node measures and stays linked);
 *   a press that begins on a dimmed screen only brings it back to full;
 *   held 5,000ms, the warning (NCORE_LM_WARN); released from 5,000ms, the
 *   choice OFF / KEEP ON (NCORE_LM_ASK); held 10,000ms, the unbind
 *   (ncore_latch_out_t's unbind, once) and no choice.  On a
 *   board that reads its touch (ncore_latch_cfg_t's touch) the choice
 *   opens on KEEP ON, a touch zone's detent moves the focus, and a tapped
 *   OFF or KEEP ON (ncore_latch_in_t's pick) answers it; without
 *   touch it opens on OFF, a key press takes OFF, and 10,000ms without a
 *   press, or a hold of 1,000ms, take KEEP ON.
 * - The cell (ncore_policy.h, NCORE_BAT_*): under 3.50V low; under 3.30V
 *   for 3 readings in a row the cutoff: NCORE_LM_EMPTY for
 *   NCORE_LATCH_EMPTY_MS with the link ended, then the latch released.
 *   During an update the threshold is 3.00V.
 * - Auto off: no link, no touch, no key and no console hold for
 *   auto_off_ms (0 never), then off as the key's OFF.  A link holds the
 *   node on; only the cutoff switches a linked node off.
 * - Off (key, auto off, the panel's OFF, the console): the link ends, the
 *   backlight goes dark, the latch is released.  On the cell the board
 *   goes dark within the release.  The board cannot tell USB is present
 *   (no GPIO sees it): still running NCORE_LATCH_GONE_MS after the
 *   release, it is on USB and cannot switch itself off.  It shows
 *   NCORE_LM_ON_USB at dim_pct for NCORE_LATCH_USB_LIT_MS, then blanks;
 *   a key press restarts it.
 * - Dimming: dim_ms (0 never) without a touch or a key edge, the
 *   backlight goes to dim_pct; a touch or a key press brings full_pct
 *   back.
 * - While an update runs the key's OFF is taken as KEEP ON.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dial_button.h"
#include "ncore_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The step's period, ms. */
#define NCORE_LATCH_STEP_MS 20u
/** @brief How long the cutoff shows BATTERY EMPTY before the release, ms. */
#define NCORE_LATCH_EMPTY_MS 2000u
/** @brief Still running this long after the release: on USB, ms. */
#define NCORE_LATCH_GONE_MS 500u
/** @brief How long the ON USB message stays lit before it blanks, ms. */
#define NCORE_LATCH_USB_LIT_MS 5000u
/** @brief The backlight's levels, %. @{ */
#define NCORE_LATCH_FULL_PCT 100u /**< full */
#define NCORE_LATCH_DIM_PCT  30u  /**< dimmed */
/** @} */
/** @brief AUTO OFF's default, min. */
#define NCORE_AUTO_OFF_MIN_DEFAULT 10u
/** @brief DIM AFTER's default, s. */
#define NCORE_DIM_S_DEFAULT 30u

/** @brief What the face shows for the power, over the role's face. */
typedef enum {
    NCORE_LM_NONE = 0,  /**< nothing: the role's face */
    NCORE_LM_WARN,      /**< RELEASE NOW TO SWITCH OFF */
    NCORE_LM_ASK,       /**< OFF / KEEP ON */
    NCORE_LM_EMPTY,     /**< BATTERY EMPTY, before the release */
    NCORE_LM_OFF,       /**< the latch is released: going dark */
    NCORE_LM_ON_USB,    /**< still running after the release: ON USB:
                             UNPLUG TO SWITCH OFF */
} ncore_lmsg_t;

/** @brief Why the node switches off. */
typedef enum {
    NCORE_LC_NONE = 0,  /**< it does not */
    NCORE_LC_KEY,       /**< the key's choice took OFF */
    NCORE_LC_AUTO,      /**< AUTO OFF ran out */
    NCORE_LC_CUTOFF,    /**< the cell under 3.30V three times */
    NCORE_LC_ASKED,     /**< the panel's OFF or the console's off */
} ncore_lcause_t;

/** @brief A board's values. */
typedef struct {
    uint32_t auto_off_ms;  /**< no hold this long: off; 0 never */
    uint32_t dim_ms;       /**< no touch or key this long: dim; 0 never */
    uint8_t  full_pct;     /**< the backlight's full level, % */
    uint8_t  dim_pct;      /**< its dimmed level, % */
    bool     touch;        /**< the board reads its touch zones */
} ncore_latch_cfg_t;

/** @brief A tapped answer of the choice OFF / KEEP ON
 *         (ncore_latch_in_t's pick). @{ */
#define NCORE_PICK_NONE 0u /**< none */
#define NCORE_PICK_OFF  1u /**< OFF tapped */
#define NCORE_PICK_KEEP 2u /**< KEEP ON tapped */
/** @} */

/** @brief What the step sees. */
typedef struct {
    uint32_t now_ms;   /**< the node's ms clock; wraps are handled */
    bool     key;      /**< the PWR key is down */
    int32_t  turns;    /**< touch zone detents since the last step,
                            clockwise positive; 0 without touch */
    bool     touch;    /**< a touch since the last step */
    bool     link;     /**< a central is connected */
    bool     stay;     /**< the console holds the node on */
    bool     update;   /**< a firmware update's transfer or install runs */
    bool     bat_new;  /**< bat_mv is a new reading (once a second) */
    uint16_t bat_mv;   /**< the cell, mV, or NCORE_BAT_ERR */
    bool     off;      /**< switch off now: the panel's OFF or the
                            console's off */
    uint8_t  pick;     /**< NCORE_PICK_*: an answer of the choice tapped
                            on the screen, taken as a key press on that
                            focus; nothing outside the choice */
} ncore_latch_in_t;

/** @brief What the caller does after a step. */
typedef struct {
    uint8_t      backlight;  /**< the backlight, % */
    bool         release;    /**< release the latch now (once) */
    bool         end_link;   /**< end the link and stop advertising now
                                  (once) */
    bool         restart;    /**< restart the node now: a key press after
                                  an off on USB (once) */
    ncore_lmsg_t msg;        /**< the power's message over the face */
    bool         focus_off;  /**< NCORE_LM_ASK: the focus on OFF */
    uint8_t      secs;       /**< NCORE_LM_ASK: s left before KEEP ON */
    bool         low;        /**< the cell is under 3.50V */
    bool         screen_off; /**< a key press switched the backlight off */
    bool         unbind;     /**< the key held 10,000ms: the linked panel
                                  forgets the node (once) */
} ncore_latch_out_t;

/** @brief The state. */
typedef struct {
    dial_button_t  btn;        /**< the key's gestures */
    ncore_policy_t pol;        /**< cutoff and auto off */
    uint8_t        stage;      /**< running, empty, released, on USB */
    uint8_t        cause;      /**< ncore_lcause_t of the off */
    uint32_t       stage_ms;   /**< when the stage began */
    uint32_t       act_ms;     /**< the last touch or key edge */
    uint16_t       bat_mv;     /**< the last reading */
    bool           armed;      /**< the key was seen released */
    bool           was_down;   /**< the key's level at the last step */
    bool           screen_off; /**< the key switched the backlight off */
    bool           wake_press; /**< the press under way began on a dimmed
                                    screen */
} ncore_latch_t;

/**
 * @brief A board's values from its settings.
 * @param cfg          receives them
 * @param auto_off_min AUTO OFF, min; 0 never
 * @param dim_s        DIM AFTER, s; 0 never
 * @param touch        the board reads its touch zones
 */
void ncore_latch_cfg(ncore_latch_cfg_t *cfg, uint8_t auto_off_min,
                     uint8_t dim_s, bool touch);

/**
 * @brief Whether a value is one of AUTO OFF's: 0 (OFF), 5, 10 or 30min.
 * @param min the value, min
 * @return true when a value is one of AUTO OFF's
 */
bool ncore_auto_off_ok(uint8_t min);

/**
 * @brief Whether a value is one of DIM AFTER's: 0 (OFF), 10, 30 or 60s.
 * @param s the value, s
 * @return true when a value is one of DIM AFTER's
 */
bool ncore_dim_ok(uint8_t s);

/**
 * @brief Start: the key not yet seen released, the clocks at @p now_ms.
 * @param l      the state
 * @param now_ms the node's ms clock
 */
void ncore_latch_init(ncore_latch_t *l, uint32_t now_ms);

/**
 * @brief One step.
 * @param l   the state
 * @param cfg the board's values
 * @param in  what the node sees
 * @param out receives what to do
 */
void ncore_latch_step(ncore_latch_t *l, const ncore_latch_cfg_t *cfg,
                      const ncore_latch_in_t *in, ncore_latch_out_t *out);

/**
 * @brief Why the node switched off, after a step that released the latch.
 * @param l the state
 * @return NCORE_LC_*
 */
ncore_lcause_t ncore_latch_cause(const ncore_latch_t *l);

/** @brief The message's longest lines, characters: the boot face's large
 *         line, and its two text lines. @{ */
#define NCORE_LATCH_TITLE_MAX 6u  /**< the large line */
#define NCORE_LATCH_LINE_MAX  16u /**< a text line */
/** @} */

/** @brief A message as the boot face's three lines. */
typedef struct {
    const char *title;                       /**< the large line */
    const char *line1;                       /**< the first text line */
    char        line2[NCORE_LATCH_LINE_MAX + 1u]; /**< the second */
} ncore_latch_text_t;

/**
 * @brief The texts of a step's message.
 * @param o     the step's output
 * @param touch the board reads its touch zones (the choice's focus shows)
 * @param lang  DK_LANG_EN or DK_LANG_DE (dialknob.h)
 * @param t     receives the texts
 * @return false for NCORE_LM_NONE: the role's face stays
 */
bool ncore_latch_text(const ncore_latch_out_t *o, bool touch,
                      uint8_t lang, ncore_latch_text_t *t);

#ifdef __cplusplus
}
#endif
