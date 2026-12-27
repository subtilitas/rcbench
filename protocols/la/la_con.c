/**
 * @file
 * @brief The LA's console words.
 *
 * See la_con.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_con.h"

#include <stdio.h>
#include <string.h>

/** @brief The usage line of `la arm`. */
#define ARM_USAGE                                                          \
    "err usage: la arm <gpio>[,<gpio>...] [edge|raw] [rate=<Hz>] "         \
    "[trig=none|edge|level:<gpio>:0|1|uart:<gpio>:<baud>:<hex>] "          \
    "[pre=<0..90>%] [pull=none|up|down] [timeout=<ms>]"

void la_con_init(la_con_t *c, la_run_t *run, const la_con_io_t *io)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    c->run = run;
    c->io = io;
}

/**
 * @brief A number: decimal, or hexadecimal after 0x; the whole text.
 *
 * @param s    The text.
 * @param len  Its characters.
 * @param out  The number, out.
 * @return     false when the text is no number or above 2^32 - 1.
 */
static bool number_n(const char *s, size_t len, uint32_t *out)
{
    uint64_t v = 0u;
    uint32_t base = 10u;
    size_t i = 0u;
    if (len > 2u && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16u;
        i = 2u;
    }
    if (i >= len) {
        return false;
    }
    for (; i < len; i++) {
        const char ch = s[i];
        uint32_t d;
        if (ch >= '0' && ch <= '9') {
            d = (uint32_t)(ch - '0');
        } else if (base == 16u && ch >= 'a' && ch <= 'f') {
            d = (uint32_t)(ch - 'a') + 10u;
        } else if (base == 16u && ch >= 'A' && ch <= 'F') {
            d = (uint32_t)(ch - 'A') + 10u;
        } else {
            return false;
        }
        v = v * base + d;
        if (v > 0xFFFFFFFFu) {
            return false;
        }
    }
    *out = (uint32_t)v;
    return true;
}

/**
 * @brief A number that is the whole token.
 *
 * @param s    The token.
 * @param out  The number, out.
 * @return     false when it is none.
 */
static bool number(const char *s, uint32_t *out)
{
    return number_n(s, strlen(s), out);
}

/**
 * @brief A hexadecimal digit's value.
 *
 * @param ch  The character.
 * @return    0 to 15, or -1.
 */
static int hex_digit(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

/**
 * @brief Splits @p s at each @p sep into at most @p max fields.
 *
 * @param s     The text.
 * @param sep   The separator.
 * @param f     The fields' starts, out.
 * @param fl    Their lengths, out.
 * @param max   Fields at most.
 * @return      Fields found; max + 1 when there are more.
 */
static unsigned split(const char *s, char sep, const char **f, size_t *fl,
                      unsigned max)
{
    unsigned k = 0u;
    const char *start = s;
    for (const char *p = s;; p++) {
        if (*p == sep || *p == '\0') {
            if (k == max) {
                return max + 1u;
            }
            f[k] = start;
            fl[k] = (size_t)(p - start);
            k++;
            if (*p == '\0') {
                return k;
            }
            start = p + 1;
        }
    }
}

/**
 * @brief The pin list: 1 to 4 GPIO numbers split by commas.  A fifth pin
 *        makes the count 5, which la_cfg_check() refuses.
 *
 * @param s  The list.
 * @param q  The request.
 * @return   false when a field is no number below 256.
 */
static bool parse_pins(const char *s, la_req_t *q)
{
    const char *f[LA_MAX_PINS];
    size_t fl[LA_MAX_PINS];
    const unsigned k = split(s, ',', f, fl, LA_MAX_PINS);
    if (k > LA_MAX_PINS) {
        q->pin_count = (uint8_t)(LA_MAX_PINS + 1u);
        return true;
    }
    for (unsigned i = 0u; i < k; i++) {
        uint32_t v;
        if (!number_n(f[i], fl[i], &v) || v > 0xFFu) {
            return false;
        }
        q->pins[i] = (uint8_t)v;
    }
    q->pin_count = (uint8_t)k;
    return true;
}

/**
 * @brief A UART pattern of hexadecimal digit pairs.  More than 8 bytes
 *        makes the length 9, which la_cfg_check() refuses.
 *
 * @param s    The digits.
 * @param len  How many.
 * @param t    The trigger.
 * @return     false on an odd count or a character that is no digit.
 */
static bool parse_pattern(const char *s, size_t len, la_trigdef_t *t)
{
    if (len == 0u || (len % 2u) != 0u) {
        return false;
    }
    for (size_t i = 0u; i < len; i++) {
        if (hex_digit(s[i]) < 0) {
            return false;
        }
    }
    if (len / 2u > LA_PATTERN_MAX) {
        t->len = (uint8_t)(LA_PATTERN_MAX + 1u);
        return true;
    }
    for (size_t i = 0u; i < len / 2u; i++) {
        t->pattern[i] = (uint8_t)((hex_digit(s[2u * i]) << 4)
                                  | hex_digit(s[2u * i + 1u]));
    }
    t->len = (uint8_t)(len / 2u);
    return true;
}

/**
 * @brief `trig=` without its name.
 *
 * @param s  The value.
 * @param t  The trigger.
 * @return   false when it does not parse.
 */
static bool parse_trig(const char *s, la_trigdef_t *t)
{
    const char *f[5];
    size_t fl[5];
    const unsigned k = split(s, ':', f, fl, 4u);
    uint32_t g;
    uint32_t v;
    memset(t, 0, sizeof(*t));
    if (k == 1u && strcmp(s, "none") == 0) {
        t->kind = LA_TRIG_NONE;
        return true;
    }
    if (k == 1u && strcmp(s, "edge") == 0) {
        t->kind = LA_TRIG_EDGE;
        return true;
    }
    if (k < 3u || k > 4u || !number_n(f[1], fl[1], &g) || g > 0xFFu) {
        return false;
    }
    t->gpio = (uint8_t)g;
    if (k == 3u && fl[0] == 5u && strncmp(f[0], "level", 5u) == 0
        && number_n(f[2], fl[2], &v) && v <= 0xFFu) {
        t->kind = LA_TRIG_LEVEL;
        t->level = (uint8_t)v;
        return true;
    }
    if (k == 4u && fl[0] == 4u && strncmp(f[0], "uart", 4u) == 0
        && number_n(f[2], fl[2], &v)) {
        t->kind = LA_TRIG_UART;
        t->baud = v;
        return parse_pattern(f[3], fl[3], t);
    }
    return false;
}

/**
 * @brief A refusal of the parse.
 *
 * @param why   The line, out; may be NULL.
 * @param wn    Its size.
 * @param what  The token's name.
 * @param tok   The token.
 * @return      always false, for the caller to return.
 */
static bool bad(char *why, size_t wn, const char *what, const char *tok)
{
    if (why != NULL && wn > 0u) {
        (void)snprintf(why, wn, "%s %.24s", what, tok);
    }
    return false;
}

/**
 * @brief One option of `la arm`.
 *
 * @param o    The token.
 * @param q    The request.
 * @param why  What did not parse, out.
 * @param wn   Its size.
 * @return     false when it does not parse.
 */
static bool parse_option(const char *o, la_req_t *q, char *why, size_t wn)
{
    uint32_t v;
    if (strcmp(o, "edge") == 0) {
        q->mode = LA_MODE_EDGE;
    } else if (strcmp(o, "raw") == 0) {
        q->mode = LA_MODE_RAW;
    } else if (strncmp(o, "rate=", 5u) == 0) {
        if (!number(o + 5, &v)) {
            return bad(why, wn, "bad rate", o + 5);
        }
        q->rate_hz = v;
    } else if (strncmp(o, "trig=", 5u) == 0) {
        if (!parse_trig(o + 5, &q->trig)) {
            return bad(why, wn, "bad trigger", o + 5);
        }
    } else if (strncmp(o, "pre=", 4u) == 0) {
        size_t len = strlen(o + 4);
        if (len > 0u && o[4u + len - 1u] == '%') {
            len--;
        }
        if (!number_n(o + 4, len, &v)) {
            return bad(why, wn, "bad pre", o + 4);
        }
        q->pre_pct = (uint8_t)(v > 0xFFu ? 0xFFu : v);
    } else if (strncmp(o, "pull=", 5u) == 0) {
        if (strcmp(o + 5, "none") == 0) {
            q->pull = LA_PULL_NONE;
        } else if (strcmp(o + 5, "up") == 0) {
            q->pull = LA_PULL_UP;
        } else if (strcmp(o + 5, "down") == 0) {
            q->pull = LA_PULL_DOWN;
        } else {
            return bad(why, wn, "bad pull", o + 5);
        }
    } else if (strncmp(o, "timeout=", 8u) == 0) {
        if (!number(o + 8, &v)) {
            return bad(why, wn, "bad timeout", o + 8);
        }
        q->timeout_ms = v;
    } else {
        return bad(why, wn, "unknown option", o);
    }
    return true;
}

bool la_con_parse_arm(char **tok, unsigned n, la_req_t *q, char *why,
                      size_t wn)
{
    la_req_default(q);
    if (n == 0u || !parse_pins(tok[0], q)) {
        return bad(why, wn, "bad pin list", n == 0u ? "" : tok[0]);
    }
    for (unsigned i = 1u; i < n; i++) {
        if (!parse_option(tok[i], q, why, wn)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief The console's room for one more paced line.
 *
 * @param c  The words.
 * @return   true when a line fits.
 */
static bool room(const la_con_t *c)
{
    return c->io->room == NULL || c->io->room(c->io->ctx) >= LA_CON_LINE_ROOM;
}

/**
 * @brief The selected pins as "13,14".
 *
 * @param s    The figures.
 * @param buf  The text, out.
 * @param n    Its size.
 */
static void pin_list(const la_status_t *s, char *buf, size_t n)
{
    size_t at = 0u;
    buf[0] = '\0';
    for (uint8_t i = 0u; i < s->pin_count && i < LA_MAX_PINS && at < n; i++) {
        const int w = snprintf(&buf[at], n - at, "%s%u", i == 0u ? "" : ",",
                               (unsigned)s->pins[i]);
        if (w < 0) {
            return;
        }
        at += (size_t)w;
    }
}

/**
 * @brief The pins of a mask as " <word>=13,14", or nothing for none.
 *
 * @param word  The word.
 * @param m     The mask.
 * @param buf   The text, out.
 * @param n     Its size.
 */
static void mask_list(const char *word, uint64_t m, char *buf, size_t n)
{
    buf[0] = '\0';
    if (m == 0u) {
        return;
    }
    int at = snprintf(buf, n, " %s=", word);
    const char *sep = "";
    for (unsigned g = 0u; g < 64u; g++) {
        if (((m >> g) & 1u) == 0u) {
            continue;
        }
        if (at < 0 || (size_t)at >= n) {
            return;
        }
        const int w = snprintf(&buf[at], n - (size_t)at, "%s%u", sep, g);
        at = w < 0 ? -1 : at + w;
        sep = ",";
    }
}

/**
 * @brief The trigger as `la arm` takes it.
 *
 * @param t    The trigger.
 * @param buf  The text, out.
 * @param n    Its size.
 */
static void trig_text(const la_trigdef_t *t, char *buf, size_t n)
{
    switch (t->kind) {
    case LA_TRIG_NONE:
        (void)snprintf(buf, n, "none");
        return;
    case LA_TRIG_LEVEL:
        (void)snprintf(buf, n, "level:%u:%u", (unsigned)t->gpio,
                       (unsigned)t->level);
        return;
    case LA_TRIG_UART: {
        int at = snprintf(buf, n, "uart:%u:%lu:", (unsigned)t->gpio,
                          (unsigned long)t->baud);
        for (uint8_t i = 0u; i < t->len && at > 0 && (size_t)at < n; i++) {
            const int w = snprintf(&buf[at], n - (size_t)at, "%02X",
                                   (unsigned)t->pattern[i]);
            at = w < 0 ? -1 : at + w;
        }
        return;
    }
    default:
        (void)snprintf(buf, n, "edge");
        return;
    }
}

/**
 * @brief The `la armed` line.
 *
 * @param c  The words, with the session running.
 */
static void say_armed(const la_con_t *c)
{
    static const char *const k_pull[] = { "none", "up", "down" };
    const la_run_t *r = c->run;
    la_status_t s;
    char pins[24];
    char trig[48];
    char watch[40];
    la_run_status(r, &s);
    pin_list(&s, pins, sizeof(pins));
    trig_text(&r->req.trig, trig, sizeof(trig));
    mask_list("watch", s.watched, watch, sizeof(watch));
    const unsigned last = (unsigned)s.span_base + s.span_width - 1u;
    if (s.mode == LA_MODE_RAW) {
        c->io->say(c->io->ctx,
                   "la armed mode=raw pins=%s span=%u-%u buf=%luB "
                   "max_samples=%lu rate=%luHz trig=%s pull=%s "
                   "timeout=%lums%s",
                   pins, (unsigned)s.span_base, last,
                   (unsigned long)r->board->buf_bytes,
                   (unsigned long)s.capacity, (unsigned long)s.rate_hz, trig,
                   k_pull[r->req.pull % 3u],
                   (unsigned long)r->req.timeout_ms, watch);
        return;
    }
    c->io->say(c->io->ctx,
               "la armed mode=edge pins=%s span=%u-%u buf=%luB "
               "max_events=%lu res=%luus trig=%s pre=%u%% pull=%s "
               "timeout=%lums%s",
               pins, (unsigned)s.span_base, last,
               (unsigned long)r->board->buf_bytes, (unsigned long)s.capacity,
               (unsigned long)(s.stamp_hz == 0u ? 0u
                                                : 1000000u / s.stamp_hz),
               trig, (unsigned)(s.capacity == 0u ? 0u
                                : (uint32_t)((uint64_t)s.pre * 100u
                                             / s.capacity)),
               k_pull[r->req.pull % 3u], (unsigned long)r->req.timeout_ms,
               watch);
}

/**
 * @brief The `la done` line, or the state for `la`.
 *
 * @param c  The words.
 */
static void say_state(const la_con_t *c)
{
    la_status_t s;
    char lost[40];
    char crc[16];
    la_run_status(c->run, &s);
    const char *unit = s.mode == LA_MODE_RAW ? "samples" : "events";
    if (s.state == LA_IDLE) {
        c->io->say(c->io->ctx, "la idle");
        return;
    }
    if (s.state == LA_RUNNING) {
        char pins[24];
        char trig[16];
        pin_list(&s, pins, sizeof(pins));
        if (s.fired) {
            (void)snprintf(trig, sizeof(trig), "%lu",
                           (unsigned long)s.trig_event);
        } else {
            (void)snprintf(trig, sizeof(trig), "wait");
        }
        c->io->say(c->io->ctx, "la running mode=%s pins=%s %s=%lu "
                               "dur_us=%lu trig=%s",
                   s.mode == LA_MODE_RAW ? "raw" : "edge", pins, unit,
                   (unsigned long)s.count, (unsigned long)s.dur_us, trig);
        return;
    }
    mask_list("lost", s.lost, lost, sizeof(lost));
    if (s.crc_ok) {
        (void)snprintf(crc, sizeof(crc), "0x%08lX", (unsigned long)s.crc);
    } else {
        (void)snprintf(crc, sizeof(crc), "pending");
    }
    c->io->say(c->io->ctx, "la done end=%s %s=%lu dur_us=%lu dropped=%lu "
                           "overflow=%lu offs=%u crc=%s%s",
               la_end_word(s.end), unit, (unsigned long)s.count,
               (unsigned long)s.dur_us, (unsigned long)s.dropped,
               (unsigned long)s.overflow, (unsigned)s.offs, crc, lost);
}

/**
 * @brief `la arm ...`.
 *
 * @param c    The words.
 * @param tok  The tokens after `arm`.
 * @param n    How many.
 */
static void do_arm(la_con_t *c, char **tok, unsigned n)
{
    la_req_t q;
    char why[LA_RUN_WHY_MAX];
    if (n == 0u) {
        c->io->say(c->io->ctx, "%s", ARM_USAGE);
        return;
    }
    if (!la_con_parse_arm(tok, n, &q, why, sizeof(why))) {
        c->io->say(c->io->ctx, "err la: %s", why);
        return;
    }
    if (la_run_arm(c->run, &q, why, sizeof(why)) != LA_ARM_OK) {
        c->io->say(c->io->ctx, "err la: %s", why);
        return;
    }
    if (c->job == LA_JOB_DUMP) {
        c->job = LA_JOB_NONE;
    }
    say_armed(c);
}

/**
 * @brief `la dump [<first> <count>]`.
 *
 * @param c    The words.
 * @param tok  The tokens after `dump`.
 * @param n    How many.
 */
static void do_dump(la_con_t *c, char **tok, unsigned n)
{
    la_status_t s;
    uint32_t first = 0u;
    uint32_t count = 0xFFFFFFFFu;
    if ((n != 0u && n != 2u)
        || (n == 2u && (!number(tok[0], &first) || !number(tok[1], &count)))) {
        c->io->say(c->io->ctx, "err usage: la dump [<first> <count>]");
        return;
    }
    la_run_status(c->run, &s);
    if (s.state != LA_DONE) {
        c->io->say(c->io->ctx, "err la: %s", s.state == LA_RUNNING
                                                 ? "a capture runs"
                                                 : "no capture to dump");
        return;
    }
    const uint32_t from = first < s.bytes ? first : s.bytes;
    const uint32_t left = s.bytes - from;
    c->job = LA_JOB_DUMP;
    c->at = from;
    c->end = from + (count < left ? count : left);
}

bool la_con_line(la_con_t *c, char **tok, unsigned n)
{
    if (c == NULL || c->run == NULL || c->io == NULL || n == 0u
        || strcmp(tok[0], "la") != 0) {
        return false;
    }
    if (n == 1u) {
        say_state(c);
    } else if (strcmp(tok[1], "arm") == 0) {
        do_arm(c, &tok[2], n - 2u);
    } else if (n == 2u && strcmp(tok[1], "pins") == 0) {
        c->job = LA_JOB_PINS;
        c->at = 0u;
        c->end = c->run->board->gpio_count;
    } else if (n == 2u && strcmp(tok[1], "stop") == 0) {
        if (!la_run_stop(c->run)) {
            c->io->say(c->io->ctx, "err la: no capture runs");
        }
    } else if (n == 2u && strcmp(tok[1], "clear") == 0) {
        if (la_run_clear(c->run)) {
            if (c->job == LA_JOB_DUMP) {
                c->job = LA_JOB_NONE;
            }
            c->io->say(c->io->ctx, "la cleared");
        } else {
            c->io->say(c->io->ctx, "err la: a capture runs");
        }
    } else if (strcmp(tok[1], "dump") == 0) {
        do_dump(c, &tok[2], n - 2u);
    } else {
        c->io->say(c->io->ctx, "err usage: la [pins|arm ...|stop|clear|"
                               "dump [<first> <count>]]");
    }
    return true;
}

/**
 * @brief The words of a class the LA refuses.
 *
 * @param cls  The class.
 * @return     The words, or NULL for a selectable pin.
 */
static const char *class_words(uint8_t cls)
{
    switch (cls) {
    case LA_PIN_ADC:     return "adc";
    case LA_PIN_NO_CONN: return "reserved no connector";
    case LA_PIN_CAN:     return "reserved CAN SPI";
    case LA_PIN_SENSOR:  return "reserved sensor bus";
    case LA_PIN_NO_RING: return "reserved outside the pass-through capture";
    default:             return NULL;
    }
}

/**
 * @brief One `la pins` line.
 *
 * @param c  The words.
 * @param s  The pins' state.
 * @param g  The pin.
 */
static void say_pin(const la_con_t *c, const la_pinstate_t *s, uint8_t g)
{
    const uint8_t cls = c->run->board->cls[g];
    const char *refused = class_words(cls);
    if (refused != NULL) {
        c->io->say(c->io->ctx, "la pin %u %s", (unsigned)g, refused);
        return;
    }
    const char *who = c->io->owner != NULL ? c->io->owner(c->io->ctx, g)
                                           : NULL;
    who = who != NULL ? who : "the bench";
    if (((s->busy >> g) & 1u) != 0u) {
        c->io->say(c->io->ctx, "la pin %u busy %s", (unsigned)g, who);
    } else if (((s->blind >> g) & 1u) != 0u) {
        c->io->say(c->io->ctx, "la pin %u blind %s", (unsigned)g, who);
    } else if (((s->held >> g) & 1u) != 0u) {
        c->io->say(c->io->ctx, "la pin %u held %s", (unsigned)g, who);
    } else {
        c->io->say(c->io->ctx, "la pin %u free", (unsigned)g);
    }
}

/**
 * @brief The listing's next lines.
 *
 * @param c  The words.
 */
static void job_step(la_con_t *c)
{
    la_pinstate_t s;
    if (c->job == LA_JOB_PINS) {
        memset(&s, 0, sizeof(s));
        c->run->ops->pins(c->run->ctx, &s);
    }
    for (unsigned k = 0u; k < LA_CON_LINES_PER_PASS && room(c); k++) {
        if (c->at >= c->end) {
            if (c->job == LA_JOB_DUMP) {
                c->io->say(c->io->ctx, "la dump end bytes=%lu",
                           (unsigned long)c->end);
            }
            c->job = LA_JOB_NONE;
            return;
        }
        if (c->job == LA_JOB_PINS) {
            const uint8_t g = (uint8_t)c->at++;
            if (c->run->board->cls[g] != LA_PIN_ABSENT) {
                say_pin(c, &s, g);
            }
            continue;
        }
        uint8_t b[LA_CON_DUMP_LINE];
        char hex[2u * LA_CON_DUMP_LINE + 1u];
        uint32_t want = c->end - c->at;
        want = want < LA_CON_DUMP_LINE ? want : LA_CON_DUMP_LINE;
        const uint32_t got = la_run_read(c->run, c->at, b, want);
        if (got == 0u) {
            c->job = LA_JOB_NONE;
            return;
        }
        for (uint32_t i = 0u; i < got; i++) {
            (void)snprintf(&hex[(size_t)2u * i], 3u, "%02X", (unsigned)b[i]);
        }
        c->io->say(c->io->ctx, "la dump %06lX %s", (unsigned long)c->at, hex);
        c->at += got;
    }
}

void la_con_pass(la_con_t *c)
{
    if (c == NULL || c->run == NULL || c->io == NULL) {
        return;
    }
    const uint8_t news = la_run_news(c->run);
    if ((news & LA_NEWS_TRIG) != 0u) {
        la_status_t s;
        la_run_status(c->run, &s);
        c->io->say(c->io->ctx, "la trig t=%lu event=%lu",
                   (unsigned long)s.trig_us,
                   (unsigned long)(s.fired ? s.trig_event : 0u));
    }
    if ((news & LA_NEWS_DONE) != 0u) {
        say_state(c);
    }
    if (c->job != LA_JOB_NONE) {
        job_step(c);
    }
}
