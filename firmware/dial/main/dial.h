/**
 * @file
 * @brief The calls the Dial firmware's parts make on each other.
 *
 * The board's pins, its INFO hardware value and its update kind are in
 * dial_board.h, by the board the image is built for.  The K518 build runs
 * the BLE peripheral, the console, the face task and its display, which
 * shows the reading faces and otherwise the boot face (dial_k518_lcd.c,
 * dial_k518_screen.c), the input task with its encoder, still touch
 * and vibration (dial_input.c, dial_k518_io.c), and its supply reading
 * and soft OFF (dial_k518.c).
 *
 * Tasks: the input task (dial_input.c) polls the encoder, the buttons and
 * the touch controller every 5ms and sends EVENT; the face task
 * (dial_main.c) takes the panel's packets, draws the face (dial_screen.c,
 * shared/dial) and sends STATUS; NimBLE's host task runs dial_ble.c's
 * callbacks; the console's REPL (read-eval-print loop) task runs
 * dial_console.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dial_face.h"
#include "dk518_enc.h"
#include "dk518_input.h"
#include "dialknob.h"
#include "gfx.h"

#include "dial_board.h"

/** @brief The face frame's size in pixels: the M5Stack Dial's display. */
#define DIAL_LCD_SIZE 240

/** @brief The input task's period, in ms. */
#define DIAL_INPUT_MS 5u
/** @brief The face task's period, in ms. */
#define DIAL_FACE_MS 50u

/* --- dial_power.c ---------------------------------------------------- */

/** @brief Drive GPIO46 high: the Dial stays on after the WAKE button is
 *         let go.  On the K518: release the backlight pin's sleep hold
 *         and start the supply reading.  The first call of app_main(). */
void dial_power_hold(void);

/** @brief Drive GPIO46 low: on the cell alone the power drops once the
 *         WAKE button is up; on USB the Dial stays on.  On the K518: deep
 *         sleep until a turn.  The switch-off's OFF calls it
 *         (dial_button.h), and an empty cell after 3s of BATTERY EMPTY. */
void dial_power_off(void);

/** @brief What the Dial knows of its supply. */
typedef struct {
    uint16_t mv;       /**< the cell's voltage, mV; 0 unknown */
    bool     known;    /**< mv is a reading */
    bool     charging; /**< the charger reports charging; false unknown */
    bool     usb;      /**< USB powers the Dial or reads its console */
    bool     low;      /**< the cell is low (the K518 alone) */
    bool     empty;    /**< the cell is empty: the Dial switches itself
                            off (the K518 alone) */
} dial_supply_t;

/**
 * @brief Read the supply.  On the M5Stack Dial no source names the pin
 *        the cell's voltage reaches, so the reading is unknown unless a
 *        test build's console injected one (`batt <mV>`).  The K518 reads
 *        GPIO1 once a second (dial_k518.c).
 * @param out the supply
 */
void dial_supply_read(dial_supply_t *out);

/**
 * @brief A test build's injected battery reading.
 * @param mv the cell's voltage, mV; 0 takes the injection back
 */
void dial_supply_inject(uint16_t mv);

/* --- dial_buzz.c ----------------------------------------------------- */

/** @brief Set up the buzzer's PWM, silent. */
void dial_buzz_init(void);
/** @brief A 3ms click, the sound of one detent. */
void dial_buzz_click(void);
/**
 * @brief A tone.
 * @param hz its frequency, 200 to 8,000Hz
 * @param ms its length, 1 to 1,000ms
 */
void dial_buzz_tone(uint32_t hz, uint32_t ms);

/** @brief What a cue confirms (dial_buzz_cue()). */
typedef enum {
    DIAL_CUE_PRESS,  /**< a touch that counts came down */
    DIAL_CUE_HOLD,   /**< HOLD taken */
    DIAL_CUE_WARN,   /**< the switch-off's warning at 5,000ms */
    DIAL_CUE_FORGET, /**< the bound panel forgotten at 10,000ms */
    DIAL_CUE_ACCEPT, /**< an update accepted */
} dial_cue_t;

/**
 * @brief A confirmation.  The M5Stack Dial beeps for the warning (600Hz,
 *        150ms) and the forget (1,000Hz, 200ms) and is silent for the
 *        rest; the K518 vibrates for each (dial_k518_io.c).
 * @param cue dial_cue_t
 */
void dial_buzz_cue(dial_cue_t cue);

/* --- dial_lcd.c ------------------------------------------------------ */

/**
 * @brief Set up SPI, the GC9A01 and the backlight, and reset the display
 *        (and with it the touch controller on the shared reset line).
 * @return true when the display answered every step
 */
bool dial_lcd_init(void);
/**
 * @brief Send rows of a frame to the display.
 * @param fb  the frame, DIAL_LCD_SIZE x DIAL_LCD_SIZE RGB565 pixels
 * @param y0  the first row
 * @param y1  one past the last row
 */
void dial_lcd_flush(const uint16_t *fb, int y0, int y1);
/**
 * @brief Send a rectangle of a frame to the display.
 * @param fb the frame, DIAL_LCD_SIZE x DIAL_LCD_SIZE RGB565 pixels
 * @param x  the first column
 * @param y  the first row
 * @param w  the columns
 * @param h  the rows
 */
void dial_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h);
/**
 * @brief Set the backlight.
 * @param pct 0 to 100%
 */
void dial_lcd_backlight(unsigned pct);

/* --- dial_k518_lcd.c, the K518 build only --------------------------- */

/** @brief The K518's frame, DK518_SIZE x DK518_SIZE RGB565 pixels in
 *         PSRAM.  @return the frame; NULL without a display */
gfx_color_t *dial_k518_frame(void);
/** @brief Send the K518's whole frame.  @return true when every strip
 *         went */
bool dial_k518_send(void);
/**
 * @brief Draw the boot face into the frame and send it: with @p force,
 *        or when the BLE name differs from that of the last boot face that
 *        went whole.
 * @param force draw and send whatever was shown
 * @return true when it drew
 */
bool dial_k518_boot(bool force);
/** @brief Before deep sleep: the display's sleep, and the backlight's pin
 *         held low through it (dial_k518_lcd.c). */
void dial_k518_lcd_sleep(void);
/** @brief Before deep sleep: the CST816S and the DRV2605 into their own
 *         sleep (dial_k518_io.c). */
void dial_k518_io_sleep(void);

/* --- dial_touch.c ---------------------------------------------------- */

/** @brief Set up the internal I2C bus and the touch controller: the
 *         FT3267 at 0x38, on the K518 the CST816S at 0x15.
 *  @return true when the controller answered; on the K518 when it was
 *          added, also while it does not answer yet */
bool dial_touch_init(void);
/**
 * @brief Read one touch point.
 * @param x the column, 0 to 239, when touched
 * @param y the row, 0 to 239, when touched
 * @return true when a finger is on the glass
 */
bool dial_touch_read(uint8_t *x, uint8_t *y);
/**
 * @brief The K518's touch point at the panel's native 0 to 359; the K518
 *        build only (dial_k518_io.c).
 * @param x the column, written for DK518_READ_DOWN
 * @param y the row, written for DK518_READ_DOWN
 * @return DK518_READ_DOWN with a finger on the glass, DK518_READ_UP
 *         without one, DK518_READ_FAIL when the I2C read failed
 */
dk518_read_t dial_k518_touch(uint16_t *x, uint16_t *y);

/** @brief Reset the K518's touch controller and write its settings again,
 *         about 60ms.  @return true when it took them */
bool dial_k518_touch_again(void);

/** @brief Whether the K518's touch controller does not answer: the knob
 *         counts no detents and sends no EVENT (dk518_watch_step()).
 *  @return true while it does not; always false on the M5Stack Dial */
bool dial_input_touch_silent(void);

/* --- dial_input.c ---------------------------------------------------- */

/** @brief Set up the encoder, the buttons and the mark pin, and start the
 *         input task. */
void dial_input_start(void);

/** @brief Input a test build's console injects, as if the hardware did. */
typedef enum {
    DIAL_INJ_TURN = 1, /**< arg detents, one every 20ms */
    DIAL_INJ_PRESS,    /**< a press of the screen button */
    DIAL_INJ_HOLD,     /**< a hold of the screen button */
    DIAL_INJ_TAP,      /**< a tap on the glass at x, y */
    DIAL_INJ_PING,     /**< an EVENT at once */
} dial_inj_kind_t;

/**
 * @brief Queue an injected input for the input task.
 * @param kind dial_inj_kind_t
 * @param arg  TURN: detents, -1,000 to 1,000
 * @param x    TAP: column, 0 to 239
 * @param y    TAP: row, 0 to 239
 * @return false when the queue is full
 */
bool dial_input_inject(uint8_t kind, int32_t arg, uint8_t x, uint8_t y);

/** @brief The update's confirming key (protocols/bleota): a press
 *         accepts, a hold of 1,000ms refuses.  The M5Stack Dial's screen
 *         button; on the K518 the key made from its still touch.
 *  @return true while it is pressed */
bool dial_input_update_key(void);
/** @brief The K518's confirming key with the offer it belongs to, for
 *         devota_offer_key(); the K518 build only.
 *  @param offer receives the offer's identity
 *  @return true while it is pressed */
bool dial_input_offer_key(uint32_t *offer);
/**
 * @brief What the K518's face last sent whole; the K518 build only.
 * @param shown the update's question for @p offer is on the display;
 *              false for any other face, the battery's EMPTY included
 * @param offer the confirmation's identity
 */
void dial_input_offer_shown(bool shown, uint32_t offer);

/** @brief Turns and touches since the start, for the switch-off without a
 *         panel (dial_idle.h).  @return the count; it moves on while a finger or
 *         a button is down */
uint32_t dial_input_acts(void);

/** @brief Whether the Dial clicks per detent.  Default ON; the panel's
 *         SCREEN flag and the console's `sound` set it. @param on ON */
void dial_input_sound(bool on);
/** @brief Whether the Dial clicks per detent. @return ON */
bool dial_input_sound_on(void);
/**
 * @brief Tell the input task of the panel's packets: while
 *        dk_link_lost() of them holds, it sends no EVENT and no keepalive.
 * @param any     a panel packet came on this connection
 * @param last_ms the last one's arrival, ms
 * @param view    when a PRESS goes, dial_view() of the model
 */
void dial_input_link(bool any, uint32_t last_ms, uint8_t view);

/**
 * @brief The switch-off's state for the face: fill the view's off,
 *        off_lit, off_focus and off_secs as the input task last set them.
 * @param v the view
 */
void dial_input_off(dial_face_view_t *v);

/** @brief What the input task last sent, for the console. */
typedef struct {
    uint8_t  seq;       /**< the last EVENT's seq */
    int16_t  counter;   /**< the detent counter */
    uint32_t sent;      /**< EVENTs handed to the stack */
    uint32_t unsent;    /**< EVENTs the stack refused or no link took */
} dial_input_stats_t;
/** @brief Copy the input task's counts. @param out the counts */
void dial_input_stats(dial_input_stats_t *out);
#if CONFIG_RCBENCH_DIAL_BOARD_K518
/**
 * @brief The K518 encoder's decode with its counts, for `status`.
 * @param out receives a copy
 */
void dial_input_enc_counts(dk518_enc_t *out);
/** @brief Print the K518 encoder's last 32 raw edges, each as the ms since
 *         the edge before, both lines before and after it and how long the
 *         level that ended lasted, then both lines now: the console's
 *         `enc`. */
void dial_input_enc_dump(void);
#endif

/* --- dial_ble.c ------------------------------------------------------ */

/** @brief Start NimBLE: the GATT server, the bound panel from NVS
 *         (non-volatile storage), the advertising. */
void dial_ble_start(void);
/** @brief Whether the panel is connected and subscribed to EVENT.
 *  @return true when an EVENT can go */
bool dial_ble_ready(void);
/**
 * @brief Notify an EVENT.
 * @param pkt the packet
 * @param len DK_LEN_EVENT
 * @return true when the packet was handed to the stack
 */
bool dial_ble_send_event(const uint8_t *pkt, size_t len);
/**
 * @brief Set the STATUS value and notify it when subscribed.
 * @param pkt the packet
 * @param len DK_LEN_STATUS
 */
void dial_ble_send_status(const uint8_t *pkt, size_t len);
/**
 * @brief Take one packet the panel wrote to SCREEN.
 * @param buf  DK_PKT_MAX bytes
 * @param len  its length
 * @return false when none waits
 */
bool dial_ble_take(uint8_t *buf, size_t *len);
/** @brief A turn happened: ask for latency 0 if the link idles at
 *         DK_LATENCY_IDLE. @param now_ms the time, ms */
void dial_ble_turned(uint32_t now_ms);
/** @brief Ask for DK_LATENCY_IDLE after DK_IDLE_MS without a turn; called
 *         by the face task */
void dial_ble_poll(void);
/** @brief Forget the bound panel: clear NVS and the accept list, end the
 *         link, advertise to anyone. */
void dial_ble_forget(void);
/** @brief End the link: the panel sees a disconnect.  The console's `drop`
 *         and the face task's LINK LOST rule (dk_face_drop()) call it. */
void dial_ble_drop(void);
/** @brief Whether a panel is bound. @return true when bound */
bool dial_ble_bound(void);
/** @brief Whether a panel may be bound and the store does not give it: the
 *         Dial advertises to nobody until dial_ble_forget().
 *  @return true while the store does not give it */
bool dial_ble_bond_unread(void);
/** @brief The connection count: it changes at every connect, so the face
 *         task resets its model. @return the count */
uint32_t dial_ble_link_count(void);
/** @brief The last disconnect's reason.
 *  @return NimBLE's code, 0 before the first disconnect */
uint16_t dial_ble_last_reason(void);
/** @brief Parameter requests the host refused.
 *  @return the count since the start */
uint32_t dial_ble_param_fails(void);
/** @brief The link's RSSI on the Dial. @return dBm, or DK_RSSI_NONE */
int8_t dial_ble_rssi(void);
/** @brief The advertised name, "DIAL-3A10". @return the name */
const char *dial_ble_name(void);
/**
 * @brief The Dial's and the bound panel's addresses as text.
 * @param own   20 bytes: "A0:B1:C2:7F:3A:10"
 * @param panel 20 bytes: the bound panel with " P" or " R", or ""
 */
void dial_ble_addresses(char *own, char *panel);
/** @brief The low 16 bits of the last STATE's panel ms, for EVENT's echo.
 *  @param ms the value */
void dial_ble_set_echo(uint16_t ms);
/** @brief The echo EVENT carries. @return the echoed counter */
uint16_t dial_ble_echo(void);

/* --- dial_console.c -------------------------------------------------- */

/** @brief Start the USB console's REPL with the `dial>` prompt. */
void dial_console_start(void);

/* --- dial_screen.c --------------------------------------------------- */

/**
 * @brief Start the face renderer over its const ring tables and bind it to
 *        the frame.
 * @param fb the frame, DIAL_LCD_SIZE x DIAL_LCD_SIZE RGB565 pixels
 * @return true when the renderer started
 */
bool dial_screen_init(gfx_color_t *fb);

/**
 * @brief Draw what changed on the face (shared/dial) and send only the
 *        rectangles of the frame that were written; with @p all the whole
 *        frame is drawn and sent.
 * @param f   the panel's model
 * @param v   the Dial's state
 * @param all draw and send the whole frame
 * @return true when a pixel was sent
 */
bool dial_screen_show(const dk_face_t *f, const dial_face_view_t *v,
                      bool all);
