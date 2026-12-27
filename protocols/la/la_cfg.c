/**
 * @file
 * @brief The LA's configuration check.
 *
 * See la_cfg.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_cfg.h"

#include <stdio.h>
#include <string.h>

/** @brief The default capture length, ms. */
#define TIMEOUT_DEFAULT_MS 10000u
/** @brief The default pre-trigger share, percent. */
#define PRE_DEFAULT 10u

void la_req_default(la_req_t *r)
{
    if (r == NULL) {
        return;
    }
    memset(r, 0, sizeof(*r));
    r->mode       = LA_MODE_EDGE;
    r->trig.kind  = LA_TRIG_EDGE;
    r->pre_pct    = (uint8_t)PRE_DEFAULT;
    r->pull       = LA_PULL_NONE;
    r->timeout_ms = TIMEOUT_DEFAULT_MS;
}

/**
 * @brief Records a refusal.
 *
 * @param p     The plan.
 * @param e     The refusal.
 * @param gpio  The pin it names, or LA_NO_GPIO.
 * @return      @p e.
 */
static la_err_t refuse(la_plan_t *p, la_err_t e, uint8_t gpio)
{
    p->err  = e;
    p->gpio = gpio;
    return e;
}

/**
 * @brief The refusal of a pin's class; LA_OK for a selectable pin.
 *
 * @param c  The class.
 * @return   The refusal.
 */
static la_err_t class_refusal(uint8_t c)
{
    switch (c) {
    case LA_PIN_FREE:    return LA_OK;
    case LA_PIN_ADC:     return LA_E_ADC;
    case LA_PIN_NO_CONN: return LA_E_NO_CONN;
    case LA_PIN_CAN:     return LA_E_CAN;
    case LA_PIN_SENSOR:  return LA_E_SENSOR;
    case LA_PIN_NO_RING: return LA_E_NO_RING;
    default:             return LA_E_ABSENT;
    }
}

/**
 * @brief Whether a pin's edges would flood the buffer from inside a span.
 *
 * @param b     The board.
 * @param s     The pins' state.
 * @param gpio  The pin.
 * @return      LA_E_CAN, LA_E_SENSOR or LA_E_BUSY; LA_OK when it would not.
 */
static la_err_t floods(const la_board_t *b, const la_pinstate_t *s,
                       uint8_t gpio)
{
    if (b->cls[gpio] == LA_PIN_CAN) {
        return LA_E_CAN;
    }
    if (b->cls[gpio] == LA_PIN_SENSOR) {
        return LA_E_SENSOR;
    }
    if ((s->busy >> gpio) & 1u) {
        return LA_E_BUSY;
    }
    return LA_OK;
}

/**
 * @brief The pin list and each pin.
 *
 * @param b  The board.
 * @param r  The request.
 * @param s  The pins' state.
 * @param p  The plan.
 * @return   LA_OK or the refusal.
 */
static la_err_t check_pins(const la_board_t *b, const la_req_t *r,
                           const la_pinstate_t *s, la_plan_t *p)
{
    if (r->pin_count == 0u) {
        return refuse(p, LA_E_NO_PINS, LA_NO_GPIO);
    }
    if (r->pin_count > LA_MAX_PINS) {
        return refuse(p, LA_E_TOO_MANY, LA_NO_GPIO);
    }
    for (uint8_t i = 0u; i < r->pin_count; i++) {
        const uint8_t g = r->pins[i];
        if (g >= b->gpio_count) {
            return refuse(p, LA_E_ABSENT, g);
        }
        const la_err_t e = class_refusal(b->cls[g]);
        if (e != LA_OK) {
            return refuse(p, e, g);
        }
        if ((s->busy >> g) & 1u) {
            return refuse(p, LA_E_BUSY, g);
        }
        if ((s->blind >> g) & 1u) {
            return refuse(p, LA_E_BLIND, g);
        }
        for (uint8_t j = 0u; j < i; j++) {
            if (r->pins[j] == g) {
                return refuse(p, LA_E_DUP, g);
            }
        }
        if ((s->held >> g) & 1u) {
            p->watched |= 1ull << g;
        }
    }
    return LA_OK;
}

/**
 * @brief The span the state holds and the selected pins' mask.
 *
 * @param b  The board.
 * @param r  The request.
 * @param s  The pins' state.
 * @param p  The plan.
 * @return   LA_OK or the refusal.
 */
static la_err_t check_span(const la_board_t *b, const la_req_t *r,
                           const la_pinstate_t *s, la_plan_t *p)
{
    uint8_t lo = r->pins[0];
    uint8_t hi = r->pins[0];
    for (uint8_t i = 1u; i < r->pin_count; i++) {
        lo = r->pins[i] < lo ? r->pins[i] : lo;
        hi = r->pins[i] > hi ? r->pins[i] : hi;
    }
    if (b->ring_width != 0u) {
        p->span_base  = b->ring_base;
        p->span_width = b->ring_width;
    } else {
        p->span_base  = lo;
        p->span_width = (uint8_t)(hi - lo + 1u);
        if (p->span_width > LA_SPAN_MAX) {
            return refuse(p, LA_E_SPAN, LA_NO_GPIO);
        }
        for (uint8_t g = lo; g <= hi; g++) {
            const la_err_t why = floods(b, s, g);
            if (why != LA_OK) {
                p->why = why;
                return refuse(p, LA_E_SPAN_FLOOD, g);
            }
        }
    }
    for (uint8_t i = 0u; i < r->pin_count; i++) {
        p->mask |= 1u << (r->pins[i] - p->span_base);
    }
    return LA_OK;
}

/**
 * @brief The whole divider nearest to @p sys_hz / @p rate.
 *
 * @param sys_hz  The system clock, Hz.
 * @param rate    The rate, above 0.
 * @return        The divider.
 */
static uint64_t div_of(uint32_t sys_hz, uint64_t rate)
{
    return ((uint64_t)sys_hz + rate / 2u) / rate;
}

/**
 * @brief The raw rate: the nearest whole divider of the system clock.
 *
 * @param b  The board.
 * @param r  The request.
 * @param p  The plan.
 * @return   LA_OK or the refusal.
 */
static la_err_t check_rate(const la_board_t *b, const la_req_t *r,
                           la_plan_t *p)
{
    const uint64_t rate = r->rate_hz;
    if (rate * LA_DIV_MIN > b->sys_hz) {
        p->limit = b->sys_hz / LA_DIV_MIN;
        return refuse(p, LA_E_RATE_HIGH, LA_NO_GPIO);
    }
    /* The lowest rate whose divider rounds to LA_DIV_MAX or less: from
     * sys_hz / 65,535.5 upwards. */
    uint64_t low = 2u * (uint64_t)b->sys_hz / (2u * LA_DIV_MAX + 1u);
    while (low == 0u || div_of(b->sys_hz, low) > LA_DIV_MAX) {
        low++;
    }
    p->limit = (uint32_t)low;
    if (rate < low) {
        return refuse(p, LA_E_RATE_LOW, LA_NO_GPIO);
    }
    /* From LA_DIV_MIN (rate at most sys_hz / 6) to LA_DIV_MAX (rate at
     * least low). */
    p->limit   = 0u;
    p->divider = (uint32_t)div_of(b->sys_hz, rate);
    p->rate_hz = b->sys_hz / p->divider;
    return LA_OK;
}

/**
 * @brief Whether a pin is one of the selected ones.
 *
 * @param r     The request.
 * @param gpio  The pin.
 * @return      true when a pin is one of the selected ones.
 */
static bool selected(const la_req_t *r, uint8_t gpio)
{
    for (uint8_t i = 0u; i < r->pin_count; i++) {
        if (r->pins[i] == gpio) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The trigger.
 *
 * @param b  The board.
 * @param r  The request.
 * @param p  The plan.
 * @return   LA_OK or the refusal.
 */
static la_err_t check_trig(const la_board_t *b, const la_req_t *r,
                           la_plan_t *p)
{
    const la_trigdef_t *t = &r->trig;
    switch (t->kind) {
    case LA_TRIG_NONE:
    case LA_TRIG_EDGE:
        return LA_OK;
    case LA_TRIG_LEVEL:
        if (!selected(r, t->gpio)) {
            return refuse(p, LA_E_TRIG_PIN, t->gpio);
        }
        if (t->level > 1u) {
            return refuse(p, LA_E_TRIG_LEVEL, t->gpio);
        }
        return LA_OK;
    case LA_TRIG_UART:
        break;
    default:
        return refuse(p, LA_E_TRIG_KIND, LA_NO_GPIO);
    }
    if (!selected(r, t->gpio)) {
        return refuse(p, LA_E_TRIG_PIN, t->gpio);
    }
    if (r->mode != LA_MODE_EDGE) {
        return refuse(p, LA_E_UART_RAW, t->gpio);
    }
    if (t->baud < LA_BAUD_MIN) {
        p->limit = LA_BAUD_MIN;
        return refuse(p, LA_E_BAUD_LOW, t->gpio);
    }
    if ((uint64_t)t->baud * LA_BIT_TICKS_MIN > b->stamp_hz) {
        p->limit = b->stamp_hz / LA_BIT_TICKS_MIN;
        return refuse(p, LA_E_BAUD_HIGH, t->gpio);
    }
    if (t->len == 0u || t->len > LA_PATTERN_MAX) {
        return refuse(p, LA_E_PATTERN, t->gpio);
    }
    return LA_OK;
}

/**
 * @brief The capacity, the layout and the share before the trigger.
 *
 * A trigger the CPU evaluates (UART, or any trigger on a board without an
 * LA program) runs the capture as a ring; one the PIO program waits for
 * starts the record at the trigger, and nothing comes before it.
 *
 * @param b  The board.
 * @param r  The request.
 * @param p  The plan.
 * @return   LA_OK or the refusal.
 */
static la_err_t check_buf(const la_board_t *b, const la_req_t *r,
                          la_plan_t *p)
{
    if (r->mode == LA_MODE_RAW) {
        p->sample_bits = la_raw_bits(p->span_width);
        p->capacity    = la_raw_capacity(b->buf_bytes, p->span_width);
    } else {
        p->stamp_hz = b->stamp_hz;
        p->capacity = la_edge_capacity(b->buf_bytes, b->event_bytes);
        p->ring = b->ring_width != 0u || r->trig.kind == LA_TRIG_UART;
        if (p->ring && b->ring_width == 0u) {
            /* A DMA ring is a power of two of at most 2^15 bytes. */
            uint32_t n = LA_RING_EVENTS_MAX;
            while (n > p->capacity) {
                n >>= 1;
            }
            p->capacity = n;
        }
    }
    if (p->capacity == 0u) {
        return refuse(p, LA_E_BUF, LA_NO_GPIO);
    }
    if (p->ring && r->trig.kind != LA_TRIG_NONE) {
        p->pre = (uint32_t)((uint64_t)p->capacity * r->pre_pct / 100u);
    }
    return LA_OK;
}

la_err_t la_cfg_check(const la_board_t *b, const la_req_t *r,
                      const la_pinstate_t *s, la_plan_t *out)
{
    static const la_pinstate_t none = { 0u, 0u, 0u };
    if (out == NULL) {
        return LA_E_ARG;
    }
    memset(out, 0, sizeof(*out));
    out->gpio = LA_NO_GPIO;
    if (b == NULL || b->cls == NULL || r == NULL) {
        return refuse(out, LA_E_ARG, LA_NO_GPIO);
    }
    if (s == NULL) {
        s = &none;
    }
    la_err_t e = check_pins(b, r, s, out);
    if (e != LA_OK) {
        return e;
    }
    if (r->mode != LA_MODE_EDGE && r->mode != LA_MODE_RAW) {
        return refuse(out, LA_E_MODE, LA_NO_GPIO);
    }
    if (r->mode == LA_MODE_RAW && b->ring_width != 0u) {
        return refuse(out, LA_E_RAW_RING, LA_NO_GPIO);
    }
    e = check_span(b, r, s, out);
    if (e == LA_OK && r->mode == LA_MODE_RAW) {
        e = check_rate(b, r, out);
    }
    if (e == LA_OK) {
        e = check_trig(b, r, out);
    }
    if (e != LA_OK) {
        return e;
    }
    if (r->pre_pct > LA_PRE_MAX) {
        return refuse(out, LA_E_PRE, LA_NO_GPIO);
    }
    if (r->pull != LA_PULL_NONE && r->pull != LA_PULL_UP
        && r->pull != LA_PULL_DOWN) {
        return refuse(out, LA_E_PULL, LA_NO_GPIO);
    }
    if (r->timeout_ms == 0u || r->timeout_ms > LA_TIMEOUT_MAX_MS) {
        return refuse(out, LA_E_TIMEOUT, LA_NO_GPIO);
    }
    return check_buf(b, r, out);
}

/**
 * @brief The words a span refusal names its pin by.
 *
 * @param why  LA_E_CAN, LA_E_SENSOR or LA_E_BUSY.
 * @return     The words.
 */
static const char *flood_words(la_err_t why)
{
    switch (why) {
    case LA_E_CAN:    return "on the CAN SPI";
    case LA_E_SENSOR: return "on the sensor bus";
    default:          return "on a bus in use";
    }
}

/**
 * @brief The line of a refusal without a pin.
 *
 * @param e  The refusal.
 * @return   The line, or NULL for a refusal that names a pin.
 */
static const char *plain_text(la_err_t e)
{
    switch (e) {
    case LA_OK:           return "ok";
    case LA_E_ARG:        return "no request";
    case LA_E_NO_PINS:    return "no pin given";
    case LA_E_TOO_MANY:   return "more than 4 pins";
    case LA_E_MODE:       return "unknown mode";
    case LA_E_RAW_RING:   return "raw mode needs a PIO program, this board "
                                 "captures edges";
    case LA_E_TRIG_KIND:  return "unknown trigger";
    case LA_E_PATTERN:    return "the pattern holds 1 to 8 bytes";
    case LA_E_PRE:        return "pre is above 90%";
    case LA_E_PULL:       return "unknown pull";
    case LA_E_TIMEOUT:    return "timeout is outside 1 to 600000ms";
    case LA_E_BUF:        return "the buffer holds no capture";
    default:              return NULL;
    }
}

/**
 * @brief The words after the pin of a refusal that names one.
 *
 * @param e  The refusal.
 * @return   The words.
 */
static const char *pin_words(la_err_t e)
{
    switch (e) {
    case LA_E_DUP:        return "is given twice";
    case LA_E_ADC:        return "is an ADC pin";
    case LA_E_NO_CONN:    return "has no connector on this board";
    case LA_E_CAN:        return "is on the CAN SPI";
    case LA_E_SENSOR:     return "is on the sensor bus";
    case LA_E_BUSY:       return "is on a bus in use";
    case LA_E_NO_RING:    return "is outside the pass-through capture";
    case LA_E_BLIND:      return "reads 0, its input is off";
    case LA_E_TRIG_PIN:   return "is not a selected pin";
    case LA_E_TRIG_LEVEL: return "has a level other than 0 and 1";
    case LA_E_UART_RAW:   return "has a UART trigger, which needs edge mode";
    default:              return "is not on this board";
    }
}

int la_cfg_text(const la_plan_t *p, char *buf, size_t n)
{
    if (p == NULL || buf == NULL || n == 0u) {
        return 0;
    }
    const char *plain = plain_text(p->err);
    const unsigned g = p->gpio;
    const unsigned long lim = p->limit;
    switch (p->err) {
    case LA_E_SPAN:
        return snprintf(buf, n, "span %u-%u is wider than 8 pins",
                        (unsigned)p->span_base,
                        (unsigned)(p->span_base + p->span_width - 1u));
    case LA_E_SPAN_FLOOD:
        return snprintf(buf, n, "span %u-%u holds gpio %u %s",
                        (unsigned)p->span_base,
                        (unsigned)(p->span_base + p->span_width - 1u), g,
                        flood_words(p->why));
    case LA_E_RATE_HIGH:
        return snprintf(buf, n, "rate is above %luHz", lim);
    case LA_E_RATE_LOW:
        return snprintf(buf, n, "rate is below %luHz", lim);
    case LA_E_BAUD_LOW:
        return snprintf(buf, n, "baud is below %lu", lim);
    case LA_E_BAUD_HIGH:
        return snprintf(buf, n, "baud is above %lu", lim);
    default:
        break;
    }
    if (plain != NULL) {
        return snprintf(buf, n, "%s", plain);
    }
    const bool trig = p->err == LA_E_TRIG_PIN || p->err == LA_E_TRIG_LEVEL
                      || p->err == LA_E_UART_RAW;
    return snprintf(buf, n, "%sgpio %u %s", trig ? "trigger " : "", g,
                    pin_words(p->err));
}
