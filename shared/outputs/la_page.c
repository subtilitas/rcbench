/**
 * @file
 * @brief The LA_CTL and LA_DATA pages of the bench logic analyser.
 *
 * See la_page.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_page.h"

#include <stddef.h>
#include <string.h>

#include "link_crc.h"
#include "link_msg.h"

_Static_assert(LINK_LC_W_COUNT == LINK_LC_W_STAGED0 + LINK_LC_W_STAGED,
               "LA_CTL: the staged registers end the write area");
_Static_assert(LINK_LD_BYTES == 62u, "LA_DATA: 62 bytes a block");
_Static_assert(LA_MAX_PINS == 4u, "LA_CTL stages 4 pins");
_Static_assert(LA_PATTERN_MAX == 8u, "LA_CTL stages 8 pattern bytes");

/** @brief A pin slot that names no pin. */
#define NO_PIN 0xFFu

/** @brief The index in la_page_t's staged[] of LA_CTL write register @p reg. */
#define ST(reg) ((unsigned)(reg) - LINK_LC_W_STAGED0)

/**
 * @brief The low word of a 32-bit value.
 *
 * @param v  The value.
 * @return   Bits 0 to 15.
 */
static uint16_t lo16(uint32_t v)
{
    return (uint16_t)(v & 0xFFFFu);
}

/**
 * @brief The high word of a 32-bit value.
 *
 * @param v  The value.
 * @return   Bits 16 to 31.
 */
static uint16_t hi16(uint32_t v)
{
    return (uint16_t)(v >> 16);
}

/**
 * @brief Two registers as a 32-bit value, the low word first.
 *
 * @param r  The low word's register.
 * @return   The 32 bits as one number.
 */
static uint32_t join32(const uint16_t *r)
{
    return (uint32_t)r[0] | ((uint32_t)r[1] << 16);
}

/**
 * @brief Two bytes as a register, @p lo in the low byte.
 *
 * @param lo  The low byte.
 * @param hi  The high byte.
 * @return    The register.
 */
static uint16_t pack(uint8_t lo, uint8_t hi)
{
    return (uint16_t)((uint16_t)lo | (uint16_t)((uint16_t)hi << 8));
}

/**
 * @brief The source's state, or an idle one without a source.
 *
 * @param p    The pages.
 * @param out  Receives the state.
 */
static void src_status(const la_page_t *p, la_src_status_t *out)
{
    memset(out, 0, sizeof(*out));
    out->trig = LINK_LA_NO_TRIG;
    if (p->src != NULL && p->src->status != NULL) {
        p->src->status(p->src->ctx, out);
    }
}

/**
 * @brief Whether a capture waits or runs.
 *
 * @param s  The source's state.
 * @return   true for LINK_LA_WAIT and LINK_LA_RUN.
 */
static bool running(const la_src_status_t *s)
{
    return s->state == LINK_LA_WAIT || s->state == LINK_LA_RUN;
}

/**
 * @brief Blocks of LINK_LD_BYTES a capture of @p bytes takes; 0 for one the
 *        pages cannot carry.
 *
 * @param bytes  The capture's length.
 * @return       The blocks.
 */
static uint32_t blocks_of(uint32_t bytes)
{
    if (bytes > LINK_LA_BYTES_MAX) {
        return 0u;
    }
    return (bytes + LINK_LD_BYTES - 1u) / LINK_LD_BYTES;
}

/**
 * @brief Whether the pages serve the source's capture: one held, of a
 *        length they can carry.
 *
 * @param s  The source's state.
 * @return   true when LA_DATA serves it.
 */
static bool held(const la_src_status_t *s)
{
    return s->state == LINK_LA_DONE && s->bytes <= LINK_LA_BYTES_MAX;
}

void la_page_init(la_page_t *p, const la_src_t *src)
{
    memset(p, 0, sizeof(*p));
    p->src = src;
    p->cfg_err = (uint8_t)LA_OK;
    p->cfg_gpio = LA_NO_GPIO;
    la_page_stage(NULL, p->staged);
}

void la_page_source(la_page_t *p, const la_src_t *src)
{
    p->src = src;
}

void la_page_ctl_read(const la_page_t *p, uint8_t off, uint8_t n,
                      uint16_t *out)
{
    la_src_status_t s;
    uint16_t r[LINK_LC_COUNT];

    src_status(p, &s);
    memset(r, 0, sizeof(r));
    r[LINK_LC_STATE] = (uint16_t)s.state;
    r[LINK_LC_SEQ] = p->seq;
    r[LINK_LC_REF] = p->ref;
    r[LINK_LC_CFG] = pack(p->cfg_err, p->cfg_gpio);
    r[LINK_LC_GEN] = s.gen;
    r[LINK_LC_FLAGS] = (uint16_t)((s.flags & (uint16_t)~LINK_LC_F_SOURCE)
                                  | (p->src != NULL ? LINK_LC_F_SOURCE : 0u));
    if (s.state != LINK_LA_IDLE) {
        /* What the capture is: also while it waits or runs. */
        r[LINK_LC_FORMAT] = (uint16_t)s.format;
        r[LINK_LC_SPAN] = pack(s.span_base, s.span_width);
        r[LINK_LC_MASK_LO] = lo16(s.mask);
        r[LINK_LC_MASK_HI] = hi16(s.mask);
        r[LINK_LC_RATE_LO] = lo16(s.rate_hz);
        r[LINK_LC_RATE_HI] = hi16(s.rate_hz);
    }
    const uint32_t trig = s.state == LINK_LA_IDLE ? LINK_LA_NO_TRIG : s.trig;
    r[LINK_LC_TRIG_LO] = lo16(trig);
    r[LINK_LC_TRIG_HI] = hi16(trig);
    if (held(&s)) {
        /* What a fetch needs: only of a capture that no longer moves. */
        r[LINK_LC_END] = (uint16_t)s.end;
        r[LINK_LC_COUNT_LO] = lo16(s.count);
        r[LINK_LC_COUNT_HI] = hi16(s.count);
        r[LINK_LC_BYTES_LO] = lo16(s.bytes);
        r[LINK_LC_BYTES_HI] = hi16(s.bytes);
        r[LINK_LC_CRC_LO] = lo16(s.crc);
        r[LINK_LC_CRC_HI] = hi16(s.crc);
        r[LINK_LC_BLOCKS] = (uint16_t)blocks_of(s.bytes);
    }
    if ((unsigned)off + n <= (unsigned)LINK_LC_COUNT) {
        memcpy(out, &r[off], (size_t)n * sizeof(r[0]));
    }
}

/**
 * @brief ARM: the gate, the staged request, then the source.
 *
 * @param p      The pages.
 * @param crc    LINK_LC_W_CRC of the command.
 * @param g      The bench; NULL counts as ARMED.
 * @return       The link_la_ref_t.
 */
static link_la_ref_t do_arm(la_page_t *p, uint16_t crc, const la_gate_t *g)
{
    p->cfg_err = (uint8_t)LA_OK;
    p->cfg_gpio = LA_NO_GPIO;
    /* SAFE first: whatever else is wrong, an ARMED bank is the answer. */
    if (g == NULL || g->armed) {
        return LINK_LA_REF_ARMED;
    }
    if (g->update) {
        return LINK_LA_REF_UPDATE;
    }
    if (p->src == NULL || p->src->arm == NULL) {
        return LINK_LA_REF_NO_SOURCE;
    }
    la_src_status_t s;
    src_status(p, &s);
    if (running(&s)) {
        return LINK_LA_REF_RUNNING;
    }
    if (crc != link_regs_crc(p->staged, LINK_LC_W_STAGED)) {
        return LINK_LA_REF_STAGED;
    }
    la_req_t req;
    if (!la_page_unstage(p->staged, &req)) {
        return LINK_LA_REF_RANGE;
    }
    la_err_t err = LA_OK;
    uint8_t gpio = LA_NO_GPIO;
    const link_la_ref_t ref = p->src->arm(p->src->ctx, &req, &err, &gpio);
    if (ref == LINK_LA_REF_CONFIG) {
        p->cfg_err = (uint8_t)err;
        p->cfg_gpio = gpio;
    }
    if (ref == LINK_LA_REF_NONE) {
        p->block = 0u;
    }
    return ref;
}

/**
 * @brief Carry out a command taken.
 *
 * @param p    The pages.
 * @param op   The link_la_op_t.
 * @param crc  LINK_LC_W_CRC of the command.
 * @param g    The bench; NULL counts as ARMED.
 * @return     The link_la_ref_t.
 */
static link_la_ref_t run(la_page_t *p, uint16_t op, uint16_t crc,
                         const la_gate_t *g)
{
    if (op == (uint16_t)LINK_LA_OP_ARM) {
        return do_arm(p, crc, g);
    }
    if (p->src == NULL) {
        return LINK_LA_REF_NO_SOURCE;
    }
    la_src_status_t s;
    src_status(p, &s);
    if (op == (uint16_t)LINK_LA_OP_STOP) {
        if (running(&s) && p->src->stop != NULL) {
            p->src->stop(p->src->ctx, LINK_LA_END_STOP);
        }
        return LINK_LA_REF_NONE;
    }
    /* CLEAR */
    if (running(&s)) {
        return LINK_LA_REF_RUNNING;
    }
    if (p->src->clear != NULL) {
        p->src->clear(p->src->ctx);
    }
    p->block = 0u;
    return LINK_LA_REF_NONE;
}

uint8_t la_page_ctl_write(la_page_t *p, uint8_t off, uint8_t n,
                          const uint16_t *in, const la_gate_t *g)
{
    if (n == 0u) {
        return 0u;
    }
    const unsigned end = (unsigned)off + n;
    if (end > (unsigned)LINK_LC_W_COUNT) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    /* A command is one frame from register 0; nothing starts inside it. */
    if (off != 0u && off < LINK_LC_W_STAGED0) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    if (off == 0u && end < LINK_LC_W_CMD_FRAME) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    const unsigned first = off < LINK_LC_W_STAGED0 ? LINK_LC_W_STAGED0 : off;
    if (off == 0u) {
        /* Judge the command before anything of it is stored. */
        const uint16_t op = in[LINK_LC_W_CMD];
        if (op == (uint16_t)LINK_LA_OP_NONE || op >= (uint16_t)LINK_LA_OP_COUNT
            || in[LINK_LC_W_ZERO] != 0u) {
            return (uint8_t)LINK_NACK_BAD_VALUE;
        }
        const uint16_t seq = in[LINK_LC_W_SEQ];
        const bool repeat = seq == p->seq && op == p->op;
        if (!repeat && seq != (uint16_t)(p->seq + 1u)) {
            return (uint8_t)LINK_NACK_BAD_VALUE;
        }
        for (unsigned i = first; i < end; ++i) {
            p->staged[i - LINK_LC_W_STAGED0] = in[i - off];
        }
        if (repeat) {
            return 0u;  /* taken before: acknowledged, not done again */
        }
        p->seq = seq;
        p->op = op;
        p->ref = (uint8_t)run(p, op, in[LINK_LC_W_CRC], g);
        return 0u;
    }
    for (unsigned i = first; i < end; ++i) {
        p->staged[i - LINK_LC_W_STAGED0] = in[i - off];
    }
    return 0u;
}

void la_page_data_read(const la_page_t *p, uint8_t off, uint8_t n,
                       uint16_t *out)
{
    la_src_status_t s;
    uint16_t r[LINK_LD_COUNT];

    src_status(p, &s);
    memset(r, 0, sizeof(r));
    if (!held(&s) || p->src == NULL || p->src->read == NULL) {
        r[LINK_LD_BLOCK] = LINK_LD_NONE;
    } else {
        uint8_t b[LINK_LD_BYTES];
        memset(b, 0, sizeof(b));
        r[LINK_LD_BLOCK] = p->block;
        const uint32_t at = (uint32_t)p->block * LINK_LD_BYTES;
        if (at < s.bytes) {
            uint32_t want = s.bytes - at;
            if (want > LINK_LD_BYTES) {
                want = LINK_LD_BYTES;
            }
            uint32_t got = p->src->read(p->src->ctx, at, b, want);
            if (got > want) {
                got = want;
            }
            memset(b + got, 0, sizeof(b) - got);
        }
        for (size_t i = 0; i < LINK_LD_BYTES / 2u; ++i) {
            r[LINK_LD_DATA + i] = pack(b[2u * i], b[2u * i + 1u]);
        }
    }
    if ((unsigned)off + n <= (unsigned)LINK_LD_COUNT) {
        memcpy(out, &r[off], (size_t)n * sizeof(r[0]));
    }
}

uint8_t la_page_data_write(la_page_t *p, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    if (n == 0u) {
        return 0u;
    }
    if ((unsigned)off + n > (unsigned)LINK_LD_COUNT) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    if (off != (uint8_t)LINK_LD_BLOCK || n != 1u) {
        return (uint8_t)LINK_NACK_READ_ONLY;
    }
    la_src_status_t s;
    src_status(p, &s);
    if (!held(&s)) {
        return (uint8_t)LINK_NACK_BUSY;
    }
    if ((uint32_t)in[0] >= blocks_of(s.bytes)) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    p->block = in[0];
    return 0u;
}

void la_page_service(la_page_t *p, const la_gate_t *g)
{
    if (p->src == NULL || p->src->stop == NULL) {
        return;
    }
    if (g != NULL && !g->armed) {
        return;
    }
    la_src_status_t s;
    src_status(p, &s);
    if (running(&s)) {
        /* Arming wins: the capture ends at once and keeps what it has. */
        p->src->stop(p->src->ctx, LINK_LA_END_ARMED);
    }
}

void la_page_stage(const la_req_t *r, uint16_t *staged)
{
    uint8_t pins[LA_MAX_PINS] = { NO_PIN, NO_PIN, NO_PIN, NO_PIN };
    uint8_t pat[LA_PATTERN_MAX];

    memset(staged, 0, sizeof(uint16_t) * LINK_LC_W_STAGED);
    memset(pat, 0, sizeof(pat));
    if (r != NULL) {
        for (unsigned i = 0; i < LA_MAX_PINS && i < r->pin_count; ++i) {
            pins[i] = r->pins[i];
        }
        for (unsigned i = 0; i < LA_PATTERN_MAX && i < r->trig.len; ++i) {
            pat[i] = r->trig.pattern[i];
        }
    }
    uint16_t *w = staged;
    w[ST(LINK_LC_W_PINS01)] = pack(pins[0], pins[1]);
    w[ST(LINK_LC_W_PINS23)] = pack(pins[2], pins[3]);
    if (r == NULL) {
        return;
    }
    w[ST(LINK_LC_W_MODE)] = pack((uint8_t)r->mode, (uint8_t)r->pull);
    w[ST(LINK_LC_W_RATE_LO)] = lo16(r->rate_hz);
    w[ST(LINK_LC_W_RATE_HI)] = hi16(r->rate_hz);
    w[ST(LINK_LC_W_TRIG)] = pack((uint8_t)r->trig.kind, r->trig.gpio);
    w[ST(LINK_LC_W_LEVEL)] = pack(r->trig.level, r->pre_pct);
    w[ST(LINK_LC_W_TIMEOUT_LO)] = lo16(r->timeout_ms);
    w[ST(LINK_LC_W_TIMEOUT_HI)] = hi16(r->timeout_ms);
    w[ST(LINK_LC_W_BAUD_LO)] = lo16(r->trig.baud);
    w[ST(LINK_LC_W_BAUD_HI)] = hi16(r->trig.baud);
    w[ST(LINK_LC_W_PAT_LEN)] = r->trig.len;
    for (size_t i = 0; i < LA_PATTERN_MAX / 2u; ++i) {
        w[ST(LINK_LC_W_PAT0) + i] = pack(pat[2u * i], pat[2u * i + 1u]);
    }
}

bool la_page_unstage(const uint16_t *staged, la_req_t *r)
{
    const uint16_t *w = staged;
    const uint8_t pins[LA_MAX_PINS] = {
        (uint8_t)(w[ST(LINK_LC_W_PINS01)] & 0xFFu),
        (uint8_t)(w[ST(LINK_LC_W_PINS01)] >> 8),
        (uint8_t)(w[ST(LINK_LC_W_PINS23)] & 0xFFu),
        (uint8_t)(w[ST(LINK_LC_W_PINS23)] >> 8),
    };

    memset(r, 0, sizeof(*r));
    for (unsigned i = 0; i < LA_MAX_PINS; ++i) {
        if (pins[i] == NO_PIN) {
            continue;
        }
        if (r->pin_count != i) {
            return false;  /* a pin after a gap */
        }
        r->pins[r->pin_count++] = pins[i];
    }
    if (w[ST(LINK_LC_W_PAT_LEN)] > LA_PATTERN_MAX) {
        return false;
    }
    r->mode = (la_mode_t)(w[ST(LINK_LC_W_MODE)] & 0xFFu);
    r->pull = (la_pull_t)(w[ST(LINK_LC_W_MODE)] >> 8);
    r->rate_hz = join32(&w[ST(LINK_LC_W_RATE_LO)]);
    r->trig.kind = (la_trig_kind_t)(w[ST(LINK_LC_W_TRIG)] & 0xFFu);
    r->trig.gpio = (uint8_t)(w[ST(LINK_LC_W_TRIG)] >> 8);
    r->trig.level = (uint8_t)(w[ST(LINK_LC_W_LEVEL)] & 0xFFu);
    r->pre_pct = (uint8_t)(w[ST(LINK_LC_W_LEVEL)] >> 8);
    r->timeout_ms = join32(&w[ST(LINK_LC_W_TIMEOUT_LO)]);
    r->trig.baud = join32(&w[ST(LINK_LC_W_BAUD_LO)]);
    r->trig.len = (uint8_t)w[ST(LINK_LC_W_PAT_LEN)];
    for (size_t i = 0; i < LA_PATTERN_MAX / 2u; ++i) {
        r->trig.pattern[2u * i] = (uint8_t)(w[ST(LINK_LC_W_PAT0) + i] & 0xFFu);
        r->trig.pattern[2u * i + 1u] = (uint8_t)(w[ST(LINK_LC_W_PAT0) + i] >> 8);
    }
    return true;
}
