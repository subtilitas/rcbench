/**
 * @file
 * @brief The bench logic analyser's (LA) configuration check: a request
 *        (pins, mode, rate, trigger, pre-trigger share, pull, timeout)
 *        against a board's pin table and the pins' state at arming, turned
 *        into a plan (span, divider, capacity) or one refusal.
 *
 * The LA drives nothing.  A pin the bench holds (an output, a UART, a
 * programming port) is allowed: the LA watches it and its holder keeps
 * driving it.  The plan names those pins in @c watched.  Refused are:
 *
 * - pins the board does not bring out, and ADC (analog-to-digital
 *   converter) pins, which are not 5V tolerant;
 * - pins without a connector on a board that has fixed connectors;
 * - pins whose edges would flood the buffer: the CAN (Controller Area
 *   Network) controller's SPI (Serial Peripheral Interface) at 10MHz, the
 *   sensor bus, and any bus the caller names busy at arming;
 * - pins whose input is off (a plain DShot or PPM pad reads 0);
 * - on a board without a PIO program for the LA (the remote servo node),
 *   pins outside its pass-through capture.
 *
 * The span rule.  On a board with a PIO (programmable input/output)
 * program for the LA, the capture reads one span of contiguous pins, from
 * the lowest selected pin to the highest, at most LA_SPAN_MAX (8) pins.
 * A span that holds a pin whose edges would flood the buffer is refused,
 * also when that pin is not selected.
 *
 * Raw rates are sys_hz / n for whole n from LA_DIV_MIN (6) to LA_DIV_MAX
 * (65,535): 25MHz to 2,289Hz at 150MHz.  The divider is the rate rounded to
 * the nearest whole n; there is no fractional divider, which adds jitter.
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_cfg.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_CFG_H
#define RCBENCH_LA_CFG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "la_fmt.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The smallest raw divider: 25MHz at 150MHz. */
#define LA_DIV_MIN 6u
/** @brief The largest raw divider: 2,289Hz at 150MHz. */
#define LA_DIV_MAX 65535u
/** @brief Bytes a UART pattern holds, at most. */
#define LA_PATTERN_MAX 8u
/** @brief The lowest UART trigger baud rate. */
#define LA_BAUD_MIN 300u
/** @brief Stamp ticks a UART bit takes, at least. */
#define LA_BIT_TICKS_MIN 4u
/** @brief The largest pre-trigger share, percent. */
#define LA_PRE_MAX 90u
/** @brief The longest capture, ms. */
#define LA_TIMEOUT_MAX_MS 600000u
/** @brief A GPIO number that names no pin. */
#define LA_NO_GPIO 0xFFu
/**
 * @brief The capture buffer of boards 1 and 2 in the logic analyser image
 *        (rcbench-iomcu-la): 408KiB, 83,558 events of 5B.  The image keeps
 *        2KiB of heap and about 11KiB of RAM free beside it.
 */
#define LA_BUF_MODULE 417792u

/** @brief What a board's pin is to the LA. */
typedef enum {
    LA_PIN_FREE    = 0, /**< selectable, held by the bench or not */
    LA_PIN_ABSENT  = 1, /**< not brought out on this board */
    LA_PIN_ADC     = 2, /**< an ADC pin, not 5V tolerant */
    LA_PIN_NO_CONN = 3, /**< no connector; may sit inside a span */
    LA_PIN_CAN     = 4, /**< the CAN controller's SPI and INT */
    LA_PIN_SENSOR  = 5, /**< the sensor bus */
    LA_PIN_NO_RING = 6, /**< outside the pass-through capture */
} la_pin_class_t;

/** @brief A board as the LA sees it. */
typedef struct {
    const char    *name;        /**< for messages */
    const uint8_t *cls;         /**< la_pin_class_t of each GPIO */
    uint8_t        gpio_count;  /**< GPIOs the chip has: 30 or 48 */
    uint8_t        ring_base;   /**< GPIO of state bit 0 when @c ring_width */
    uint8_t        ring_width;  /**< 0: a PIO span; else the capture's pins */
    uint8_t        event_bytes; /**< LA_EVENT_BYTES or LA_EVENT_BYTES_WIDE */
    uint32_t       buf_bytes;   /**< the capture buffer */
    uint32_t       sys_hz;      /**< the system clock the PIO runs at */
    uint32_t       stamp_hz;    /**< the edge stamps' clock */
} la_board_t;

/** @brief The RP2350-CAN module wired by hand (rcbench-iomcu). */
extern const la_board_t la_board_module;
/** @brief The rbmod carrier (rcbench-iomcu-rbmod). */
extern const la_board_t la_board_rbmod;
/** @brief The remote servo node (rcbench-iomcu-rsn). */
extern const la_board_t la_board_rsn;

/** @brief The triggers. */
typedef enum {
    LA_TRIG_NONE  = 0, /**< start at once: event or sample 0 */
    LA_TRIG_EDGE  = 1, /**< the first change of a selected pin */
    LA_TRIG_LEVEL = 2, /**< one pin at a level */
    LA_TRIG_UART  = 3, /**< a UART byte pattern, 8N1, edge mode only */
} la_trig_kind_t;

/** @brief A trigger as asked for. */
typedef struct {
    la_trig_kind_t kind;   /**< the trigger */
    uint8_t        gpio;   /**< the pin of LEVEL and UART */
    uint8_t        level;  /**< LEVEL: 0 or 1 */
    uint32_t       baud;   /**< UART: bits a second */
    uint8_t        pattern[LA_PATTERN_MAX]; /**< UART: the bytes */
    uint8_t        len;    /**< UART: bytes in @c pattern, 1 to 8 */
} la_trigdef_t;

/** @brief The pin pulls. */
typedef enum {
    LA_PULL_NONE = 0, /**< no pull (the default) */
    LA_PULL_UP   = 1, /**< the internal pull-up */
    LA_PULL_DOWN = 2, /**< the internal pull-down */
} la_pull_t;

/** @brief A capture as asked for (`la arm`). */
typedef struct {
    uint8_t      pins[LA_MAX_PINS]; /**< the GPIOs */
    uint8_t      pin_count;  /**< 1 to LA_MAX_PINS */
    la_mode_t    mode;       /**< edge or raw */
    uint32_t     rate_hz;    /**< raw: the sample rate asked for */
    la_trigdef_t trig;       /**< the trigger */
    uint8_t      pre_pct;    /**< share before the trigger, 0 to 90 */
    la_pull_t    pull;       /**< the pins' pull */
    uint32_t     timeout_ms; /**< 1 to LA_TIMEOUT_MAX_MS */
} la_req_t;

/** @brief The pins' state at arming, one bit per GPIO. */
typedef struct {
    uint64_t held;  /**< the bench holds them: watched, not driven */
    uint64_t blind; /**< their input is off: they read 0 */
    uint64_t busy;  /**< a bus in use whose edges would flood the buffer */
} la_pinstate_t;

/** @brief The refusals, one per check. */
typedef enum {
    LA_OK = 0,          /**< the plan is good */
    LA_E_ARG,           /**< a NULL argument */
    LA_E_NO_PINS,       /**< no pin given */
    LA_E_TOO_MANY,      /**< more than LA_MAX_PINS */
    LA_E_DUP,           /**< a pin given twice */
    LA_E_ABSENT,        /**< not on this board */
    LA_E_ADC,           /**< an ADC pin */
    LA_E_NO_CONN,       /**< no connector */
    LA_E_CAN,           /**< on the CAN SPI */
    LA_E_SENSOR,        /**< on the sensor bus */
    LA_E_BUSY,          /**< on a bus in use */
    LA_E_NO_RING,       /**< outside the pass-through capture */
    LA_E_BLIND,         /**< its input is off */
    LA_E_MODE,          /**< an unknown mode */
    LA_E_RAW_RING,      /**< raw mode on a board without an LA program */
    LA_E_SPAN,          /**< the span is wider than LA_SPAN_MAX */
    LA_E_SPAN_FLOOD,    /**< the span holds a flooding pin */
    LA_E_RATE_HIGH,     /**< raw rate above sys_hz / LA_DIV_MIN */
    LA_E_RATE_LOW,      /**< raw rate below sys_hz / LA_DIV_MAX */
    LA_E_TRIG_KIND,     /**< an unknown trigger */
    LA_E_TRIG_PIN,      /**< the trigger's pin is not selected */
    LA_E_TRIG_LEVEL,    /**< a level other than 0 and 1 */
    LA_E_UART_RAW,      /**< the UART trigger in raw mode */
    LA_E_BAUD_LOW,      /**< below LA_BAUD_MIN */
    LA_E_BAUD_HIGH,     /**< a bit shorter than LA_BIT_TICKS_MIN stamps */
    LA_E_PATTERN,       /**< a pattern of 0 or more than 8 bytes */
    LA_E_PRE,           /**< a pre-trigger share above LA_PRE_MAX */
    LA_E_PULL,          /**< an unknown pull */
    LA_E_TIMEOUT,       /**< a timeout of 0 or above LA_TIMEOUT_MAX_MS */
    LA_E_BUF,           /**< the buffer holds no event or sample */
} la_err_t;

/** @brief A checked capture, or what refused it. */
typedef struct {
    la_err_t  err;         /**< LA_OK or the first refusal */
    uint8_t   gpio;        /**< the pin the refusal names, or LA_NO_GPIO */
    uint8_t   span_base;   /**< GPIO of state bit 0 */
    uint8_t   span_width;  /**< pins the state holds */
    uint8_t   sample_bits; /**< raw: 4 or 8; edge: 0 */
    uint32_t  mask;        /**< the selected pins' bits in a state */
    uint64_t  watched;     /**< selected pins the bench holds */
    uint32_t  divider;     /**< raw: sys_hz / rate, LA_DIV_MIN to LA_DIV_MAX */
    uint32_t  rate_hz;     /**< raw: sys_hz / divider, rounded down */
    uint32_t  stamp_hz;    /**< edge: the stamps' clock */
    bool      ring;        /**< the capture runs as a ring until the trigger */
    uint32_t  capacity;    /**< events (edge) or samples (raw) */
    uint32_t  pre;         /**< of @c capacity, kept before the trigger */
    uint32_t  limit;       /**< the limit a RATE or BAUD refusal names */
    la_err_t  why;         /**< SPAN_FLOOD: LA_E_CAN, LA_E_SENSOR or LA_E_BUSY */
} la_plan_t;

/**
 * @brief Checks a request against a board and the pins' state.
 *
 * The checks run in this order and the first refusal ends them: the pin
 * list, each pin, the mode, the span, the rate, the trigger, the
 * pre-trigger share, the pull, the timeout, the buffer.
 *
 * @param b    The board.
 * @param r    The request.
 * @param s    The pins' state at arming; NULL for none held, blind or busy.
 * @param out  The plan, out; on a refusal @c err and @c gpio name it.
 * @return     LA_OK or the refusal.
 */
la_err_t la_cfg_check(const la_board_t *b, const la_req_t *r,
                      const la_pinstate_t *s, la_plan_t *out);

/**
 * @brief The refusal of a plan as one line without a prefix, for
 *        `err la: <line>`; "ok" for LA_OK.
 *
 * @param p    The plan la_cfg_check() wrote.
 * @param buf  The line, out; always terminated when @p n > 0.
 * @param n    Its size; 64 bytes hold every line.
 * @return     Characters the full line takes, as snprintf() counts them.
 */
int la_cfg_text(const la_plan_t *p, char *buf, size_t n);

/**
 * @brief A request with the console's defaults: edge mode, trigger on the
 *        first edge, 10% before the trigger, no pull, 10,000ms timeout, no
 *        pins.
 *
 * @param r  The request, out.
 */
void la_req_default(la_req_t *r);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_CFG_H */
