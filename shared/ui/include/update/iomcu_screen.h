/**
 * @file
 * @brief IOMCU (SCREEN_IOMCU), from SETUP's IOMCU tile: the IOmcu's image,
 *        the switch to the logic analyser (LA) image and back, and the
 *        LA's capture while that image runs.
 *
 * The left column names the image the IOmcu runs and, under the LA image,
 * the capture LA_CTL describes: its state, its events or samples, its
 * trigger and why it ended, then where SAVE TO CARD stands.
 *
 * The right column holds the controls.  Under the normal image:
 * RBMOD CARRIER with the answer to the question of board_ask.h and ASK
 * AGAIN, for an IOmcu the question is put about, and
 * HOLD 2s: INSTALL LOGIC ANALYSER, which takes a press while the link is
 * up, the bench is SAFE, no ARM is on its way, no IOmcu update runs and the
 * panel carries the LA image of the board.  Under the LA image:
 *
 * - PIN, the board's LA pins in GPIO order, stepped with "-" and "+";
 * - MODE, EDGE or RAW 1MHz, two tabs;
 * - ARM, a tap: one pin, the trigger on its first edge, 10% before the
 *   trigger, no pull, 10,000ms timeout;
 * - STOP, on the touch, while a capture waits or records;
 * - SAVE TO CARD, a tap, while a capture is held and no save runs: the
 *   capture to BENCH/LA/LAnnn.SR and LAnnn.TXT;
 * - HOLD 2s: BACK TO NORMAL IMAGE, under the same gates as the install.
 *
 * The panel feeds the screen with iomcu_screen_set_view() each frame and
 * takes the operator's command with iomcu_screen_take().  The screen holds
 * no link and no card of its own.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The board's LA pins the screen can step through, at most. */
#define IOMCU_PINS_MAX 32u

/** @brief Where SAVE TO CARD stands. */
typedef enum {
    IOMCU_SAVE_IDLE = 0, /**< none asked                           */
    IOMCU_SAVE_FETCH,    /**< the capture comes over the link      */
    IOMCU_SAVE_WAIT,     /**< the link is lost; the fetch waits    */
    IOMCU_SAVE_WRITE,    /**< the files are written                */
    IOMCU_SAVE_DONE,     /**< both files are on the card           */
    IOMCU_SAVE_FAILED,   /**< none is; @c why says why             */
} iomcu_save_t;

/** @brief Why a save failed. */
typedef enum {
    IOMCU_WHY_NONE = 0, /**< it did not                            */
    IOMCU_WHY_NO_CARD,  /**< no card in the slot                   */
    IOMCU_WHY_FULL,     /**< the card or BENCH/LA is full          */
    IOMCU_WHY_CARD,     /**< the card refused a write, or went     */
    IOMCU_WHY_LINK,     /**< the link stayed lost                  */
    IOMCU_WHY_FETCH,    /**< the capture changed or failed its CRC */
    IOMCU_WHY_MEMORY,   /**< the panel had no memory for it        */
    IOMCU_WHY_STOPPED,  /**< an ARM ended it                       */
    IOMCU_WHY_NOTHING,  /**< no capture is held                    */
} iomcu_why_t;

/** @brief What the screen shows, as the panel hands it over. */
typedef struct {
    bool     link_up;        /**< the IOmcu answers                     */
    bool     la_image;       /**< it runs the LA image                  */
    bool     la_carried;     /**< the panel carries the board's LA image */
    bool     normal_carried; /**< and its normal image                  */
    bool     switching;      /**< an IOmcu update runs                  */
    bool     arming;         /**< an ARM is on its way: no update starts */
    uint8_t  carrier;        /**< RBMOD CARRIER, a board_ask_row_t      */
    bool     carrier_ready;  /**< ASK AGAIN takes a press               */
    uint8_t  state;          /**< LA_CTL STATE, a link_la_state_t       */
    uint8_t  format;         /**< LA_CTL FORMAT, a link_la_format_t     */
    uint8_t  end;            /**< LA_CTL END, a link_la_end_t           */
    uint8_t  ref;            /**< LA_CTL REF, a link_la_ref_t           */
    uint32_t count;          /**< events or samples held                */
    uint32_t trig;           /**< the trigger's event or sample, or
                                  LINK_LA_NO_TRIG                       */
    uint8_t  save;           /**< an iomcu_save_t                       */
    uint8_t  why;            /**< an iomcu_why_t                        */
    uint16_t number;         /**< nnn of the files saved last           */
    uint32_t blocks;         /**< blocks fetched                        */
    uint32_t blocks_total;   /**< blocks the capture takes              */
    uint8_t  pins[IOMCU_PINS_MAX]; /**< the board's LA pins, GPIO order */
    uint8_t  pin_count;      /**< in @c pins                            */
} iomcu_view_t;

/** @brief What the operator asked for. */
typedef enum {
    IOMCU_CMD_NONE = 0,  /**< nothing                                   */
    IOMCU_CMD_INSTALL,   /**< HOLD 2s: INSTALL LOGIC ANALYSER           */
    IOMCU_CMD_NORMAL,    /**< HOLD 2s: BACK TO NORMAL IMAGE             */
    IOMCU_CMD_ARM,       /**< ARM on @c pin in @c raw or edge mode      */
    IOMCU_CMD_STOP,      /**< STOP                                      */
    IOMCU_CMD_SAVE,      /**< SAVE TO CARD                              */
    IOMCU_CMD_CARRIER,   /**< ASK AGAIN                                 */
} iomcu_cmd_op_t;

/** @brief One command. */
typedef struct {
    iomcu_cmd_op_t op;  /**< what                                     */
    uint8_t        pin; /**< ARM: the GPIO                            */
    bool           raw; /**< ARM: raw mode at 1MHz; else edge mode    */
} iomcu_cmd_t;

/** @brief The controls, for iomcu_screen_part(). */
typedef enum {
    IOMCU_PART_INSTALL = 0, /**< HOLD 2s: INSTALL LOGIC ANALYSER */
    IOMCU_PART_PIN_DOWN,    /**< PIN's "-"                       */
    IOMCU_PART_PIN_UP,      /**< PIN's "+"                       */
    IOMCU_PART_EDGE,        /**< MODE's EDGE tab                 */
    IOMCU_PART_RAW,         /**< MODE's RAW 1MHz tab             */
    IOMCU_PART_ARM,         /**< ARM                             */
    IOMCU_PART_STOP,        /**< STOP                            */
    IOMCU_PART_SAVE,        /**< SAVE TO CARD                    */
    IOMCU_PART_CARRIER,     /**< RBMOD CARRIER's ASK AGAIN       */
    IOMCU_PART_NORMAL,      /**< HOLD 2s: BACK TO NORMAL IMAGE   */
} iomcu_part_t;

/**
 * @brief The screen's table, for the router.
 * @return The table.
 */
const ui_screen_t *iomcu_screen(void);

/**
 * @brief What the screen shows from now on; copied.
 * @param v The view.
 */
void iomcu_screen_set_view(const iomcu_view_t *v);

/**
 * @brief The command the operator gave since the last call, once.
 * @param out Receives it.
 * @return true when there was one.
 */
bool iomcu_screen_take(iomcu_cmd_t *out);

/**
 * @brief Where a part lies, in the body's coordinates.
 * @param part The part.
 * @return Its rectangle.
 */
gfx_rect_t iomcu_screen_part(iomcu_part_t part);

/**
 * @brief Whether a part takes a press now.
 * @param part The part.
 * @return true when a part takes a press now.
 */
bool iomcu_screen_ready(iomcu_part_t part);

/**
 * @brief The GPIO PIN shows: one of the view's pins.
 * @return The GPIO; 0xFF while the view has none.
 */
uint8_t iomcu_screen_pin(void);

/**
 * @brief Whether MODE shows RAW 1MHz.
 * @return true for raw mode.
 */
bool iomcu_screen_raw(void);

/** @brief Draw the screen whole at its next render. */
void iomcu_screen_invalidate(void);

/**
 * @brief Whether the router keeps screen @p id shut while the IOmcu runs
 *        the LA image: the screens that read or drive the IOmcu's
 *        outputs, sensors or supply (MOTOR & ESC, SERVO and its function
 *        screens, ANALYSER, BATTERY, BALANCE, OUTPUTS, SUPPLY).
 * @param id The screen.
 * @return true for those screens.
 */
bool iomcu_screen_shuts(ui_screen_id_t id);

/**
 * @brief Whether the contact of a completed hold that switches the image is
 *        still down.
 * @return true from the hold's end to the release, the change of screen or
 *         lost touch events
 */
bool iomcu_screen_held(void);

#ifdef __cplusplus
}
#endif
