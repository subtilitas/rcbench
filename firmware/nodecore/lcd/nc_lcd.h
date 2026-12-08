/**
 * @file nc_lcd.h
 * @brief The node core's display: one interface for the ILI9341V of the
 *        ES3C28P, the GC9A01 of the M5Stack Dial, the JD9853 of the
 *        Waveshare ESP32-C6-Touch-LCD-1.47 and the ST77916 of the
 *        Guition JC3636K518C, picked by the board header (NC_BOARD_LCD).
 *
 * The caller draws a whole frame of NC_LCD_W x NC_LCD_H RGB565 pixels in
 * the CPU's byte order and sends rectangles of it.  The core copies each
 * strip of up to NC_LCD_STRIP rows of the screen's width, bytes swapped,
 * into a DMA-capable (direct memory access) bounce buffer in internal RAM
 * and sends it.  On the GC9A01 and the ST77916 each strip waits for its
 * transfer's end (at most NC_LCD_STRIP_TIMEOUT_MS); a strip that timed
 * out is waited for (at most NC_LCD_LATE_MS) before the buffer is written
 * again.  On the ILI9341V and the JD9853 the window commands before a
 * strip wait for the strip before it to leave.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "nc_board.h"

/** @brief Rows one bounce buffer holds at the screen's width. */
#define NC_LCD_STRIP 20
/** @brief How long one strip may take on the wire, ms. */
#define NC_LCD_STRIP_TIMEOUT_MS 50u
/** @brief How long a flush waits for a strip left from the flush before,
 *         ms, before it gives up. */
#define NC_LCD_LATE_MS 200u

/** @brief What a board's display needs at its set-up beyond its pins. */
typedef struct {
    const void *init_cmds;  /**< ST77916: the vendor's set-up, an array of
                                 esp_lcd_st77916's st77916_lcd_init_cmd_t;
                                 NULL for the others */
    uint16_t    init_n;     /**< the commands in init_cmds */
} nc_lcd_cfg_t;

/**
 * @brief Set up the backlight (off), the bus, the panel and the bounce
 *        buffer, and reset the display.
 * @param cfg the panel's set-up commands where it needs them, else NULL
 * @return true when the display answered every step
 */
bool nc_lcd_init(const nc_lcd_cfg_t *cfg);

/**
 * @brief Set the backlight.  The ES3C28P switches it: any value above 0 is
 *        on.  The others dim it with a 5kHz PWM (pulse-width modulation).
 * @param pct 0 to 100%, larger values taken as 100%
 */
void nc_lcd_backlight(unsigned pct);

/**
 * @brief Send a rectangle of a frame to the display, clipped to the screen.
 * @param fb the frame, the size in force (nc_lcd_size()), RGB565 pixels
 * @param x  the first column
 * @param y  the first row
 * @param w  the columns
 * @param h  the rows
 * @return true when every strip went; false without a display, for a
 *         NULL frame, or when a strip was refused or did not go
 */
bool nc_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h);

/**
 * @brief The frame's size in force: NC_LCD_W x NC_LCD_H, swapped while the
 *        display is turned to landscape (nc_lcd_turn()).
 * @param w receives the width, pixels; NULL skips it
 * @param h receives the height, pixels; NULL skips it
 */
void nc_lcd_size(int *w, int *h);

#if defined(NC_LCD_TURNS) && NC_LCD_TURNS
/**
 * @brief Turn the display: the memory access control of the turn
 *        (NC_LCD_MADCTL_*) and the window's offsets; the frame is then
 *        NC_LCD_H x NC_LCD_W in landscape.  Waits for the colour transfers
 *        queued before it.  The next flush must send a whole frame drawn
 *        for the new size.
 * @param turn 0 portrait, 1 USB-C at the left, 2 USB-C at the right
 *             (dkr_face.h's DKR_TURN_*); another is refused
 * @return true when the display took the command
 */
bool nc_lcd_turn(unsigned turn);
#endif

#if NC_BOARD_LCD == NC_LCD_JD9853
/**
 * @brief Put the display to sleep for the chip's deep sleep: the picture
 *        off, the panel in sleep in.  A reset (the next start's
 *        nc_lcd_init()) wakes it.
 * @return true when the display took both commands; false without one
 */
bool nc_lcd_sleep(void);
#endif
